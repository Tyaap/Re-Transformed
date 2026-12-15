// The cache keeps the graph under the scene manager flattened into cache lines (SeSceneGraphCache_v2::ms_tCacheLines;
// line 0 is the root, then each scene's subtree in depth-first order) and three node lists: the nodes to update
// (OnUpdate, post-order), to transform (OnUpdateWorldTransform) and to render (OnRender, pre-order). Each line
// records how many entries its subtree has in each list, so a clean subtree is kept in one step. Per line dirty
// bits (SeSceneGraphCache_v2::ms_tDirtyFlags) say where the graph changed (DoCleanGraph re-traverses those
// subtrees), where nodes' update or render state changed (DoCleanUpdate / DoCleanRender rebuild their list
// entries, activating and deactivating nodes) and which lines need their world transforms updated. Edits are
// recorded as runs in a CacheManipulation and applied in one pass. DebugDump writes the cache as XML.
// Names: the original's symbols (see SeSceneGraphCache.h); DebugDump, DebugDumpNode, RenderScenes,
// GetPrevSibling, ms_bDumpSceneGraph and the lock are descriptive.
#include <map>
#include <string>
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlCore/Common/SlDebug.h"

using SeSceneGraphCache_v2::CacheLine;
using SeSceneGraphCache_v2::CacheManipulation;

using SeSceneGraphCache_v25::Cache;

unsigned int Cache::ms_uiRenderCacheVersion;  // 0x00BC4138

// Containers

template <class T>
void SlTBitArray<T>::InsertBits(unsigned int first, unsigned int count)
{
	if (count == 0)
	{
		return;
	}
	if (first == m_uSize)
	{
		// appending: the new bits are left as they are
		const unsigned int size = m_uSize + count;
		m_uSize = size;
		Reserve(size);
		m_uSize = size;
		return;
	}
	Reserve(m_uSize + count);
	const unsigned int newLast = m_uSize - 1 + count;
	const unsigned int oldLast = m_uSize - 1;
	T* const to = &m_pData[newLast >> 5];
	T* from = &m_pData[oldLast >> 5];
	T* const begin = &m_pData[first >> 5];
	const unsigned int shift = count & 0x1F;
	if (shift != 0)
	{
		T* out = to;
		if ((newLast & 0x1F) < (oldLast & 0x1F))
		{
			out = to - 1;
			*to = *from >> ((oldLast & 0x1F) - (newLast & 0x1F));
		}
		while (--from, begin <= from)
		{
			*out = (from[1] << shift) | (*from >> (32 - shift));
			--out;
		}
		const unsigned int keep = (1u << (first & 0x1F)) - 1;
		*out = ((from[1] & ~keep) << shift) | (*out & keep);
		m_uSize += count;
		return;
	}
	const int words = static_cast<int>(from - begin) + 1;
	memmove(to + 1 - words, begin, words * 4);
	m_uSize += count;
}

template <class T>
void SlTBitArray<T>::InsertSetBits(unsigned int first, unsigned int count)
{
	InsertBits(first, count);
	SetBits(first, count);
}

// The node lists: the runs move the kept entries to their new places, copy the inserted ones in
// and skip the removed ones.
template <class T>
void SeSceneGraphCache_v2::CacheManipulation<T>::Apply()
{
	if (m_uRemoved != 0 || m_tInserted.m_uSize != 0)
	{
		SlTPodArray<T>& target = *m_pTarget;
		target.Reserve(target.m_uSize + m_tInserted.m_uSize);
		// the old entries move up by the inserted count first, then the runs fill from the start
		const Run* run = m_tRuns.m_pData;
		T* write = target.m_pData;
		T* read = target.m_pData + m_tInserted.m_uSize;
		unsigned int moving = target.m_uSize;
		if (run->m_uOperation == kKeep)
		{
			moving -= run->m_uCount;
			write += run->m_uCount;
			read += run->m_uCount;
			++run;
		}
		memmove(read, write, moving * sizeof(T));
		const T* inserted = m_tInserted.m_pData;
		for (; run != m_tRuns.m_pData + m_tRuns.m_uSize; ++run)
		{
			switch (run->m_uOperation)
			{
			case kKeep:
				memmove(write, read, run->m_uCount * sizeof(T));
				write += run->m_uCount;
				read += run->m_uCount;
				break;
			case kInsert:
				memcpy(write, inserted, run->m_uCount * sizeof(T));
				write += run->m_uCount;
				inserted += run->m_uCount;
				break;
			case kRemove:
				read += run->m_uCount;
				break;
			}
		}
		const unsigned int size = m_uKept + m_tInserted.m_uSize;
		target.Reserve(size);
		target.m_uSize = size;
	}
	Reset();
}

// The cache lines: as above, and the lines keep their nodes' line indices; the world transform
// bits move with them, the graph, update and render bits start clear (inserted lines get their
// update, render and world transform bits set) and inserted lines take the current version.
template <>
void SeSceneGraphCache_v2::CacheManipulation<CacheLine>::Apply()
{
	if (m_uRemoved != 0 || m_tInserted.m_uSize != 0)
	{
		SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
		SlTPodArray<CacheLine>& target = *m_pTarget;
		target.Reserve(target.m_uSize + m_tInserted.m_uSize);
		dirty.m_tWorldTransform.Reserve(m_pTarget->m_uSize + m_tInserted.m_uSize);
		const unsigned int size = m_uKept + m_tInserted.m_uSize;
		dirty.m_tGraph.Resize(size);
		dirty.m_tUpdate.Resize(size);
		dirty.m_tRender.Resize(size);
		dirty.m_tGraph.ClearAllBits();
		dirty.m_tUpdate.ClearAllBits();
		dirty.m_tRender.ClearAllBits();

		const Run* run = m_tRuns.m_pData;
		CacheLine* write = target.m_pData;
		CacheLine* read = target.m_pData + m_tInserted.m_uSize;
		unsigned int moving = target.m_uSize;
		if (run->m_uOperation == kKeep)
		{
			moving -= run->m_uCount;
			write += run->m_uCount;
			read += run->m_uCount;
			++run;
		}
		memmove(read, write, moving * sizeof(CacheLine));
		const CacheLine* inserted = m_tInserted.m_pData;
		for (; run != m_tRuns.m_pData + m_tRuns.m_uSize; ++run)
		{
			switch (run->m_uOperation)
			{
			case kKeep:
				memmove(write, read, run->m_uCount * sizeof(CacheLine));
				if (static_cast<unsigned int>(write - target.m_pData) == write->m_pNode->m_cacheIndex)
				{
					write += run->m_uCount;
				}
				else
				{
					for (CacheLine* const end = write + run->m_uCount; write != end; ++write)
					{
						write->m_pNode->m_cacheIndex = write - target.m_pData;
					}
				}
				read += run->m_uCount;
				break;
			case kInsert:
			{
				memcpy(write, inserted, run->m_uCount * sizeof(CacheLine));
				inserted += run->m_uCount;
				const unsigned int index = write - target.m_pData;
				dirty.m_tUpdate.SetBits(index, run->m_uCount);
				dirty.m_tRender.SetBits(index, run->m_uCount);
				dirty.m_tWorldTransform.InsertSetBits(index, run->m_uCount);
				for (CacheLine* const end = write + run->m_uCount; write != end; ++write)
				{
					write->m_pNode->m_cacheIndex = write - target.m_pData;
					write->m_uAddedVersion = Cache::ms_uiRenderCacheVersion;
				}
				break;
			}
			case kRemove:
				read += run->m_uCount;
				dirty.m_tWorldTransform.RemoveBits(write - target.m_pData, run->m_uCount);
				break;
			}
		}
		m_pTarget->Reserve(size);
		m_pTarget->m_uSize = size;
	}
	Reset();
}

namespace
{
	// none of these node flags may be set for a node to be cached
	const unsigned int kFlags_Excluded = SeNodeBaseFlag_Destroying | SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo |
		SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved | SeNodeBaseFlag_ExcludeFromCache;
}

unsigned int Cache::ms_uiInitialNodeReservation = 1024u;  // 0x00B06EF0
SlTPodArray<SeNodeBase*> Cache::ms_tActiveOnUpdateNodeCache(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 4096);  // 0x00B06EF4
SlTPodArray<SeNodeBase*> Cache::ms_tActiveTransformNodeCache(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 4096);  // 0x00B06F10
SlTPodArray<SeNodeBase*> Cache::ms_tActiveOnRenderNodeCache(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 4096);  // 0x00B06F2C
CacheManipulation<SeNodeBase*> Cache::ms_tNodeManipulation1;  // 0x00BC4140
CacheManipulation<SeNodeBase*> Cache::ms_tNodeManipulation2;  // 0x00BC4188
bool Cache::ms_bDumpSceneGraph;  // 0x00BC4134
CacheManipulation<SeNodeBase*> Cache::ms_tNodeManipulation3;  // 0x00BC41D0
CacheManipulation<CacheLine> Cache::ms_tCacheManipulation;  // 0x00BC4218
SlTPodArray<unsigned int> Cache::ms_tCacheStack(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 1024);  // 0x00B06F48
SlTPodArray<unsigned int> Cache::ms_tActivateStack(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 1024);  // 0x00B06F64

// moves every array to fresh storage at least the initial reservation big (after a level)
void Cache::ReAllocateMemory()
{
	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	const unsigned int initial = Cache::ms_uiInitialNodeReservation;
	Cache::ms_tActiveOnUpdateNodeCache.Reallocate(initial <= Cache::ms_tActiveOnUpdateNodeCache.m_uCapacity ? Cache::ms_tActiveOnUpdateNodeCache.m_uCapacity : initial);
	Cache::ms_tActiveTransformNodeCache.Reallocate(initial <= Cache::ms_tActiveTransformNodeCache.m_uCapacity ? Cache::ms_tActiveTransformNodeCache.m_uCapacity : initial);
	Cache::ms_tActiveOnRenderNodeCache.Reallocate(initial <= Cache::ms_tActiveOnRenderNodeCache.m_uCapacity ? Cache::ms_tActiveOnRenderNodeCache.m_uCapacity : initial);
	dirty.m_tUpdate.Reallocate(initial <= dirty.m_tUpdate.m_uCapacity ? dirty.m_tUpdate.m_uCapacity : initial);
	dirty.m_tWorldTransform.Reallocate(initial <= dirty.m_tWorldTransform.m_uCapacity ? dirty.m_tWorldTransform.m_uCapacity : initial);
	dirty.m_tRender.Reallocate(initial <= dirty.m_tRender.m_uCapacity ? dirty.m_tRender.m_uCapacity : initial);
	dirty.m_tGraph.Reallocate(initial <= dirty.m_tGraph.m_uCapacity ? dirty.m_tGraph.m_uCapacity : initial);
	SeSceneGraphCache_v2::ms_tCacheLines.Reallocate(initial <= SeSceneGraphCache_v2::ms_tCacheLines.m_uCapacity ? SeSceneGraphCache_v2::ms_tCacheLines.m_uCapacity : initial);
	Cache::ms_tNodeManipulation1.m_tRuns.Reallocate(Cache::ms_tNodeManipulation1.m_tRuns.m_uCapacity < 1024 ? 1024 : Cache::ms_tNodeManipulation1.m_tRuns.m_uCapacity);
	Cache::ms_tNodeManipulation1.m_tInserted.Reallocate(Cache::ms_tNodeManipulation1.m_tInserted.m_uCapacity < initial ? initial
		: Cache::ms_tNodeManipulation1.m_tInserted.m_uCapacity);
	Cache::ms_tNodeManipulation2.m_tRuns.Reallocate(Cache::ms_tNodeManipulation2.m_tRuns.m_uCapacity < 1024 ? 1024 : Cache::ms_tNodeManipulation2.m_tRuns.m_uCapacity);
	Cache::ms_tNodeManipulation2.m_tInserted.Reallocate(Cache::ms_tNodeManipulation2.m_tInserted.m_uCapacity < initial ? initial
		: Cache::ms_tNodeManipulation2.m_tInserted.m_uCapacity);
	Cache::ms_tNodeManipulation3.m_tRuns.Reallocate(Cache::ms_tNodeManipulation3.m_tRuns.m_uCapacity < 1024 ? 1024 : Cache::ms_tNodeManipulation3.m_tRuns.m_uCapacity);
	Cache::ms_tNodeManipulation3.m_tInserted.Reallocate(Cache::ms_tNodeManipulation3.m_tInserted.m_uCapacity < initial ? initial
		: Cache::ms_tNodeManipulation3.m_tInserted.m_uCapacity);
	Cache::ms_tCacheManipulation.m_tRuns.Reallocate(Cache::ms_tCacheManipulation.m_tRuns.m_uCapacity < 1024 ? 1024 : Cache::ms_tCacheManipulation.m_tRuns.m_uCapacity);
	Cache::ms_tCacheManipulation.m_tInserted.Reallocate(Cache::ms_tCacheManipulation.m_tInserted.m_uCapacity < initial * 2 ? initial * 2
		: Cache::ms_tCacheManipulation.m_tInserted.m_uCapacity);
}

// the previous sibling (none for the first child, or when the node has no parent)
SePtr<SeGraphNode> SeGraphNode::GetPrevSibling() const
{
	SeGraphNode* const parent = m_pParent;
	if ((m_nodeFlags & SeNodeBaseFlag_ParentUnresolved) == 0 &&
		(parent == 0 || parent->m_pFirstChild != this))
	{
		return SePtr<SeGraphNode>(m_pPrevSibling);
	}
	return SePtr<SeGraphNode>();
}

// empties the cache down to the root line, with room for the initial reservation, and marks
// everything dirty
void Cache::Reset()
{
	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	Cache::ms_tActiveOnUpdateNodeCache.Deallocate();
	Cache::ms_tActiveTransformNodeCache.Deallocate();
	Cache::ms_tActiveOnRenderNodeCache.Deallocate();
	dirty.m_tUpdate.Deallocate();
	dirty.m_tWorldTransform.Deallocate();
	dirty.m_tRender.Deallocate();
	SeSceneGraphCache_v2::ms_tCacheLines.Deallocate();
	Cache::ms_tNodeManipulation1.Reset();
	Cache::ms_tNodeManipulation2.Reset();
	Cache::ms_tNodeManipulation3.Reset();
	Cache::ms_tCacheManipulation.Reset();

	const unsigned int initial = Cache::ms_uiInitialNodeReservation;
	Cache::ms_tActiveOnUpdateNodeCache.Reserve(initial);
	Cache::ms_tActiveTransformNodeCache.Reserve(initial);
	Cache::ms_tActiveOnRenderNodeCache.Reserve(initial);
	dirty.m_tUpdate.Reserve(initial);
	dirty.m_tWorldTransform.Reserve(initial);
	dirty.m_tRender.Reserve(initial);
	dirty.m_tGraph.Reserve(initial);
	SeSceneGraphCache_v2::ms_tCacheLines.Reserve(initial);
	Cache::ms_tNodeManipulation1.m_tInserted.Reserve(initial);
	Cache::ms_tNodeManipulation2.m_tInserted.Reserve(initial);
	Cache::ms_tNodeManipulation3.m_tInserted.Reserve(initial);
	Cache::ms_tCacheManipulation.m_tInserted.Reserve(initial * 2);

	dirty.m_uFlags |= 7;
	SeSceneGraphCache_v2::ms_tCacheLines.Append();
	dirty.m_tUpdate.PushBackSet();
	dirty.m_tWorldTransform.PushBackSet();
	dirty.m_tRender.PushBackSet();
	dirty.m_tGraph.PushBackSet();
}

// Adds lines for `node`'s subtree when the node is selected by the flags, then (for a first
// child) for its following siblings. A transform node that becomes an animator passes itself
// on to its children as theirs.
void Cache::Traverse(CacheManipulation<CacheLine>& lines, SeGraphNode* node, unsigned int flagsSet,
	unsigned int flagsClear, bool siblings, SeGraphNode* animator)
{
	if (((~node->m_nodeFlags & flagsClear) | (node->m_nodeFlags & flagsSet)) == (flagsSet | flagsClear))
	{
		const unsigned int index = lines.InsertLater();
		node->m_cacheIndex = 0;
		int isAnimator = 0;
		if ((node->m_nodeFlags & SeNodeBaseFlag_Transform) != 0)
		{
			isAnimator = static_cast<SeInstanceTransformNode*>(node)->SetAnimatorPtr(animator);
		}
		SeGraphNode* const child = node->m_pFirstChild;
		if (child != 0)
		{
			Traverse(lines, child, flagsSet, flagsClear, true, isAnimator != 0 ? node : animator);
		}
		CacheLine& line = lines.m_tInserted.m_pData[index];
		line.m_pNode = node;
		line.m_uLineCount = lines.m_tInserted.m_uSize - index;
		line.m_uUpdateNodeCount = 0;
		line.m_uTransformNodeCount = 0;
		line.m_uRenderNodeCount = 0;
	}
	if (siblings)
	{
		for (SeGraphNode* sibling = node->m_pNextSibling; sibling != 0;
			sibling = sibling->m_pNextSibling)
		{
			Traverse(lines, sibling, flagsSet, flagsClear, false, animator);
		}
	}
}

// one <Node> element per graph node of the subtree (a first child lists its siblings)
void Cache::DebugDumpNode(SeGraphNode* node)
{
	const unsigned int classId = SeGraphNode::m_SE_RTTI.m_classId;
	if (node->DerivesFrom(classId) == 0)
	{
		return;
	}
	const char* name = node->GetName();
	const unsigned int flags = node->m_nodeFlags;
	SeGraphNode* const parent = node->GetParent().Get();
	SlDebugPrintfNoLevel("<Node><Id>%u</Id><ParentId>%u</ParentId><Name>%s</Name><ClassName>%s</ClassName><Flags>%u</Flags></Node>\r\n",
		node, parent, name, node->GetClassName(), flags);
	if (node->m_pFirstChild != 0)
	{
		DebugDumpNode(node->m_pFirstChild);
	}
	const bool listSiblings = node->GetPrevSibling().Get() == 0 && node->m_pNextSibling != 0;
	if (listSiblings)
	{
		SeGraphNode* sibling = node->m_pNextSibling;
		do
		{
			DebugDumpNode(sibling);
			sibling = sibling->m_pNextSibling;
		} while (sibling != 0);
	}
}

// renders each scene's range of the render list
void Cache::RenderScenes(const SeSceneGraphCache_v25::SceneList& scenes)
{
	const SeSceneGraphCache_v25::SceneList::const_iterator last = scenes.end();
	for (SeSceneGraphCache_v25::SceneList::const_iterator it = scenes.begin(); it != last; ++it)
	{
		const unsigned int end = it->Get()->m_renderEnd;
		for (unsigned int i = it->Get()->m_renderBegin; i != end; ++i)
		{
			Cache::ms_tActiveOnRenderNodeCache.m_pData[i]->OnRender();
		}
	}
}

void Cache::Initialise(unsigned int initialNodeReservation)
{
	Cache::ms_uiInitialNodeReservation = initialNodeReservation;
	Reset();
}

// Brings the cache lines up to date with the graph: when the root is dirty the scenes are
// matched against the top-level lines first; then every subtree whose graph bit is set is
// traversed again, the clean ones kept whole. The node lists only lose the entries of the
// changed subtrees here (DoCleanUpdate / DoCleanRender add them back).
void Cache::DoCleanGraph()
{
	SeGraphNode::m_ClassMutex.Lock();
	++Cache::ms_uiRenderCacheVersion;
	Cache::ms_tNodeManipulation1.m_pTarget = &Cache::ms_tActiveOnUpdateNodeCache;
	Cache::ms_tNodeManipulation1.Reset();
	Cache::ms_tNodeManipulation2.m_pTarget = &Cache::ms_tActiveTransformNodeCache;
	Cache::ms_tNodeManipulation2.Reset();
	Cache::ms_tNodeManipulation3.m_pTarget = &Cache::ms_tActiveOnRenderNodeCache;
	Cache::ms_tNodeManipulation3.Reset();
	Cache::ms_tCacheManipulation.m_pTarget = &SeSceneGraphCache_v2::ms_tCacheLines;
	Cache::ms_tCacheManipulation.Reset();

	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	if ((dirty.m_tGraph.m_pData[0] & 1) != 0)
	{
		// the scenes: match the scene manager's scenes, in order, against the top-level lines
		dirty.m_tGraph.m_pData[0] &= ~1u;
		CacheLine* const lines = SeSceneGraphCache_v2::ms_tCacheLines.m_pData;
		const unsigned int lineCount = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
		Cache::ms_tCacheManipulation.Keep(1);
		SeSceneManager* const manager = SeSceneManager::ms_pSE_RTTI_SINGLETON;
		manager->m_instanceLock.Lock();
		++manager->m_instanceWalks;
		const SeManagedNodeMap::const_iterator end = manager->m_pInstances->end();
		SeManagedNodeMap::const_iterator it = manager->m_pInstances->begin();
		unsigned int i = 1;
		if (lineCount != 1)
		{
			do
			{
				SeGraphNode* scene = 0;
				for (; it != end; ++it)
				{
					scene = static_cast<SeGraphNode*>(it->second);
					const unsigned int classId = SeInstanceSceneNode::m_SE_RTTI.m_classId;
					if (scene->DerivesFrom(classId) != 0 && ((~scene->m_nodeFlags & kFlags_Excluded) |
						(scene->m_nodeFlags & SeNodeBaseFlag_InGraph)) == (SeNodeBaseFlag_InGraph | kFlags_Excluded))
					{
						break;
					}
				}
				if (it == end)
				{
					break;
				}
				unsigned int found = i;
				while (found != lineCount && lines[found].m_pNode != scene)
				{
					found += lines[found].m_uLineCount;
				}
				if (found == i)
				{
					// the scene is where it was: keep it all
					const CacheLine& line = lines[i];
					if (line.m_uLineCount != 0)
					{
						Cache::ms_tCacheManipulation.Keep(line.m_uLineCount);
					}
					if (line.m_uUpdateNodeCount != 0)
					{
						Cache::ms_tNodeManipulation1.Keep(line.m_uUpdateNodeCount);
					}
					if (line.m_uTransformNodeCount != 0)
					{
						Cache::ms_tNodeManipulation2.Keep(line.m_uTransformNodeCount);
					}
					if (line.m_uRenderNodeCount != 0)
					{
						Cache::ms_tNodeManipulation3.Keep(line.m_uRenderNodeCount);
					}
					i += line.m_uLineCount;
					++it;
				}
				else if (found == lineCount)
				{
					// a new scene
					const unsigned int index = Cache::ms_tCacheManipulation.InsertLater();
					scene->m_cacheIndex = 0;
					CacheLine& line = Cache::ms_tCacheManipulation.m_tInserted.m_pData[index];
					line.m_pNode = scene;
					line.m_uLineCount = 1;
					line.m_uUpdateNodeCount = 0;
					line.m_uTransformNodeCount = 0;
					line.m_uRenderNodeCount = 0;
					++it;
				}
				else
				{
					// the scenes before it are gone
					do
					{
						CacheLine& line = lines[i];
						static_cast<SeInstanceSceneNode*>(line.m_pNode)->m_renderBegin = 0;
						static_cast<SeInstanceSceneNode*>(line.m_pNode)->m_renderEnd = 0;
						if (line.m_uLineCount != 0)
						{
							Cache::ms_tCacheManipulation.Remove(line.m_uLineCount);
						}
						if (line.m_uUpdateNodeCount != 0)
						{
							Cache::ms_tNodeManipulation1.Remove(line.m_uUpdateNodeCount);
						}
						if (line.m_uTransformNodeCount != 0)
						{
							Cache::ms_tNodeManipulation2.Remove(line.m_uTransformNodeCount);
						}
						if (line.m_uRenderNodeCount != 0)
						{
							Cache::ms_tNodeManipulation3.Remove(line.m_uRenderNodeCount);
						}
						const unsigned int subtreeEnd = i + line.m_uLineCount;
						for (; i != subtreeEnd; ++i)
						{
							lines[i].m_pNode->m_cacheIndex = 0;
						}
					} while (i != found);
				}
			} while (i != lineCount);
		}
		while (i != lineCount)
		{
			CacheLine& line = lines[i];
			static_cast<SeInstanceSceneNode*>(line.m_pNode)->m_renderBegin = 0;
			static_cast<SeInstanceSceneNode*>(line.m_pNode)->m_renderEnd = 0;
			if (line.m_uLineCount != 0)
			{
				Cache::ms_tCacheManipulation.Remove(line.m_uLineCount);
			}
			if (line.m_uUpdateNodeCount != 0)
			{
				Cache::ms_tNodeManipulation1.Remove(line.m_uUpdateNodeCount);
			}
			if (line.m_uTransformNodeCount != 0)
			{
				Cache::ms_tNodeManipulation2.Remove(line.m_uTransformNodeCount);
			}
			if (line.m_uRenderNodeCount != 0)
			{
				Cache::ms_tNodeManipulation3.Remove(line.m_uRenderNodeCount);
			}
			const unsigned int subtreeEnd = i + line.m_uLineCount;
			for (; i != subtreeEnd; ++i)
			{
				lines[i].m_pNode->m_cacheIndex = 0;
			}
		}
		for (; it != end; ++it)
		{
			SeGraphNode* const scene = static_cast<SeGraphNode*>(it->second);
			const unsigned int classId = SeInstanceSceneNode::m_SE_RTTI.m_classId;
			if (scene->DerivesFrom(classId) != 0 && ((~scene->m_nodeFlags & kFlags_Excluded) |
				(scene->m_nodeFlags & SeNodeBaseFlag_InGraph)) == (SeNodeBaseFlag_InGraph | kFlags_Excluded))
			{
				const unsigned int index = Cache::ms_tCacheManipulation.InsertLater();
				scene->m_cacheIndex = 0;
				CacheLine& line = Cache::ms_tCacheManipulation.m_tInserted.m_pData[index];
				line.m_pNode = scene;
				line.m_uLineCount = 1;
				line.m_uUpdateNodeCount = 0;
				line.m_uTransformNodeCount = 0;
				line.m_uRenderNodeCount = 0;
			}
		}
		--manager->m_instanceWalks;
		manager->m_instanceLock.Unlock();
		CacheManipulation<CacheLine>& edits = Cache::ms_tCacheManipulation;
		if (edits.m_tInserted.m_uSize != 0 || edits.m_uRemoved != 0)
		{
			SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
			SlTPodArray<CacheLine>& target = *edits.m_pTarget;
			target.Reserve(target.m_uSize + edits.m_tInserted.m_uSize);
			dirty.m_tGraph.Reserve(edits.GetActiveCount());
			dirty.m_tWorldTransform.Reserve(edits.GetActiveCount());
			typedef CacheManipulation<CacheLine>::Run Run;
			const Run* run = edits.m_tRuns.m_pData;
			CacheLine* write = target.m_pData;
			CacheLine* read = target.m_pData + edits.m_tInserted.m_uSize;
			unsigned int moving = target.m_uSize;
			if (run->m_uOperation == CacheManipulation<CacheLine>::kKeep)
			{
				moving -= run->m_uCount;
				write += run->m_uCount;
				read += run->m_uCount;
				++run;
			}
			memmove(read, write, moving * sizeof(CacheLine));
			const CacheLine* inserted = edits.m_tInserted.m_pData;
			for (const Run* const end = edits.m_tRuns.m_pData + edits.m_tRuns.m_uSize; run != end; ++run)
			{
				switch (run->m_uOperation)
				{
				case CacheManipulation<CacheLine>::kKeep:
					memmove(write, read, run->m_uCount * sizeof(CacheLine));
					if (static_cast<unsigned int>(write - target.m_pData) == write->m_pNode->m_cacheIndex)
					{
						write += run->m_uCount;
					}
					else
					{
						for (CacheLine* const last = write + run->m_uCount; write != last; ++write)
						{
							write->m_pNode->m_cacheIndex = write - target.m_pData;
						}
					}
					read += run->m_uCount;
					break;
				case CacheManipulation<CacheLine>::kInsert:
					memcpy(write, inserted, run->m_uCount * sizeof(CacheLine));
					dirty.m_tGraph.InsertSetBits(write - target.m_pData, run->m_uCount);
					dirty.m_tWorldTransform.InsertSetBits(write - target.m_pData, run->m_uCount);
					for (CacheLine* const last = write + run->m_uCount; write != last; ++write)
					{
						write->m_pNode->m_cacheIndex = write - target.m_pData;
					}
					inserted += run->m_uCount;
					break;
				case CacheManipulation<CacheLine>::kRemove:
					dirty.m_tGraph.RemoveBits(write - target.m_pData, run->m_uCount);
					dirty.m_tWorldTransform.RemoveBits(write - target.m_pData, run->m_uCount);
					read += run->m_uCount;
					break;
				}
			}
			const unsigned int size = edits.m_tInserted.m_uSize + edits.m_uKept;
			target.Reserve(size);
			target.m_uSize = size;
		}
		Cache::ms_tCacheManipulation.Reset();
		Cache::ms_tNodeManipulation1.Apply();
		Cache::ms_tNodeManipulation2.Apply();
		Cache::ms_tNodeManipulation3.Apply();
	}

	// the subtrees: walk the lines, keeping clean subtrees whole and descending into those with
	// a dirty line inside (the stack holds the end of each open subtree and its line)
	CacheLine* const lines = SeSceneGraphCache_v2::ms_tCacheLines.m_pData;
	SlTPodArray<unsigned int>& stack = Cache::ms_tCacheStack;
	Cache::ms_tCacheManipulation.Keep(1);
	unsigned int renderCount = 0;
	unsigned int end = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
	unsigned int i = 1;
	if (SeSceneGraphCache_v2::ms_tCacheLines.m_uSize != 1)
	{
		for (;;)
		{
			const unsigned int next = dirty.m_tGraph.FindNextSetBit(i);
			while (i != next)
			{
				CacheLine& line = lines[i];
				const unsigned int lineEnd = i + line.m_uLineCount;
				if (next < lineEnd)
				{
					// descend: the counts become start positions until the line is closed
					stack.PushBack(end);
					stack.PushBack(i);
					end = lineEnd;
					line.m_uLineCount = Cache::ms_tCacheManipulation.GetActiveCount();
					line.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount();
					line.m_uTransformNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount();
					line.m_uRenderNodeCount = renderCount;
					Cache::ms_tCacheManipulation.Keep(1);
					if (Cache::ms_tNodeManipulation2.IsNext(line.m_pNode))
					{
						Cache::ms_tNodeManipulation2.Keep(1);
					}
					if (Cache::ms_tNodeManipulation3.IsNext(line.m_pNode))
					{
						Cache::ms_tNodeManipulation3.Keep(1);
					}
					renderCount += line.m_pNode->m_nodeBits.m_renderActive;
					++i;
					continue;
				}
				if (line.m_uUpdateNodeCount != 0)
				{
					Cache::ms_tNodeManipulation1.Keep(line.m_uUpdateNodeCount);
				}
				if (line.m_uTransformNodeCount != 0)
				{
					Cache::ms_tNodeManipulation2.Keep(line.m_uTransformNodeCount);
				}
				if (line.m_uRenderNodeCount != 0)
				{
					Cache::ms_tNodeManipulation3.Keep(line.m_uRenderNodeCount);
				}
				if (line.m_uLineCount != 0)
				{
					Cache::ms_tCacheManipulation.Keep(line.m_uLineCount);
				}
				renderCount += line.m_uRenderNodeCount;
				i = lineEnd;
				while (i == end && !stack.IsEmpty())
				{
					CacheLine& open = lines[stack.BackAndPop()];
					if (Cache::ms_tNodeManipulation1.IsNext(open.m_pNode))
					{
						Cache::ms_tNodeManipulation1.Keep(1);
					}
					open.m_uLineCount = Cache::ms_tCacheManipulation.GetActiveCount() - open.m_uLineCount;
					open.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uUpdateNodeCount;
					open.m_uRenderNodeCount = renderCount - open.m_uRenderNodeCount;
					open.m_uTransformNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uTransformNodeCount;
					end = stack.BackAndPop();
				}
			}
			if (i == SeSceneGraphCache_v2::ms_tCacheLines.m_uSize)
			{
				break;
			}

			// a dirty subtree: drop its entries and traverse it again
			CacheLine& line = lines[i];
			if (line.m_uUpdateNodeCount != 0)
			{
				Cache::ms_tNodeManipulation1.Remove(line.m_uUpdateNodeCount);
			}
			if (line.m_uTransformNodeCount != 0)
			{
				Cache::ms_tNodeManipulation2.Remove(line.m_uTransformNodeCount);
			}
			if (line.m_uRenderNodeCount != 0)
			{
				Cache::ms_tNodeManipulation3.Remove(line.m_uRenderNodeCount);
			}
			if (line.m_uLineCount != 0)
			{
				Cache::ms_tCacheManipulation.Remove(line.m_uLineCount);
			}
			dirty.m_tGraph.ClearBits(i, line.m_uLineCount);
			const unsigned int subtreeEnd = i + line.m_uLineCount;
			for (; i != subtreeEnd; ++i)
			{
				lines[i].m_pNode->m_cacheIndex = 0;
			}
			SeGraphNode* const node = line.m_pNode;
			SeGraphNode* const animator = (node->m_nodeFlags & SeNodeBaseFlag_Transform) != 0 ? static_cast<SeInstanceTransformNode*>(node)->m_pAnimator.Get() : 0;
			Traverse(Cache::ms_tCacheManipulation, node, SeNodeBaseFlag_InGraph, kFlags_Excluded, false, animator);
			bool finished = false;
			while (i == end)
			{
				if (stack.IsEmpty())
				{
					finished = true;
					break;
				}
				CacheLine& open = lines[stack.BackAndPop()];
				if (Cache::ms_tNodeManipulation1.IsNext(open.m_pNode))
				{
					Cache::ms_tNodeManipulation1.Keep(1);
				}
				open.m_uLineCount = Cache::ms_tCacheManipulation.GetActiveCount() - open.m_uLineCount;
				open.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uUpdateNodeCount;
				open.m_uRenderNodeCount = renderCount - open.m_uRenderNodeCount;
				open.m_uTransformNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uTransformNodeCount;
				end = stack.BackAndPop();
			}
			if (finished)
			{
				break;
			}
		}
	}
	Cache::ms_tCacheManipulation.Apply();
	Cache::ms_tNodeManipulation1.Apply();
	Cache::ms_tNodeManipulation2.Apply();
	Cache::ms_tNodeManipulation3.Apply();
	dirty.m_uFlags = (dirty.m_uFlags & ~1u) | 6;
	SeGraphNode::m_ClassMutex.Unlock();
}

// Rebuilds the update and world transform lists under the lines whose update bit is set: nodes
// that became active are activated (OnActivateUpdate) and listed, nodes that became inactive
// are deactivated and their subtrees dropped.
void Cache::DoCleanUpdate()
{
	Cache::ms_tNodeManipulation1.m_pTarget = &Cache::ms_tActiveOnUpdateNodeCache;
	Cache::ms_tNodeManipulation1.Reset();
	Cache::ms_tNodeManipulation2.m_pTarget = &Cache::ms_tActiveTransformNodeCache;
	Cache::ms_tNodeManipulation2.Reset();
	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	CacheLine* const lines = SeSceneGraphCache_v2::ms_tCacheLines.m_pData;
	const unsigned int lineCount = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
	SlTPodArray<unsigned int>& stack = Cache::ms_tCacheStack;
	SlTPodArray<unsigned int>& activate = Cache::ms_tActivateStack;
	unsigned int i = 1;
	unsigned int end = lineCount;
	if (lineCount != 1)
	{
		for (;;)
		{
			unsigned int next = dirty.m_tUpdate.FindNextSetBit(i);
			while (i != next)
			{
				CacheLine& line = lines[i];
				const unsigned int lineEnd = i + line.m_uLineCount;
				if (next < lineEnd)
				{
					if ((line.m_pNode->m_nodeFlags & SeNodeBaseFlag_InUpdateCache) == 0)
					{
						// nothing under an inactive node is listed
						dirty.m_tUpdate.ClearBits(i, line.m_uLineCount);
						i += line.m_uLineCount;
						next = dirty.m_tUpdate.FindNextSetBit(i);
					}
					else
					{
						stack.PushBack(end);
						stack.PushBack(i);
						end = lineEnd;
						line.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount();
						line.m_uTransformNodeCount = Cache::ms_tNodeManipulation2.GetActiveCount();
						if (Cache::ms_tNodeManipulation2.IsNext(line.m_pNode))
						{
							Cache::ms_tNodeManipulation2.Keep(1);
						}
						++i;
					}
				}
				else
				{
					if (line.m_uUpdateNodeCount != 0)
					{
						Cache::ms_tNodeManipulation1.Keep(line.m_uUpdateNodeCount);
					}
					i = lineEnd;
					if (line.m_uTransformNodeCount != 0)
					{
						Cache::ms_tNodeManipulation2.Keep(line.m_uTransformNodeCount);
					}
				}
				while (i == end && !stack.IsEmpty())
				{
					CacheLine& open = lines[stack.BackAndPop()];
					if (Cache::ms_tNodeManipulation1.IsNext(open.m_pNode))
					{
						Cache::ms_tNodeManipulation1.Keep(1);
					}
					open.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uUpdateNodeCount;
					open.m_uTransformNodeCount = Cache::ms_tNodeManipulation2.GetActiveCount() - open.m_uTransformNodeCount;
					end = stack.BackAndPop();
				}
			}
			if (i == SeSceneGraphCache_v2::ms_tCacheLines.m_uSize)
			{
				break;
			}

			// a dirty subtree: walk it line by line
			stack.PushBack(end);
			stack.PushBack(i);
			end = i + lines[i].m_uLineCount;
			unsigned int u = i;
			bool closed = false;
			while (u != end)
			{
				CacheLine& line = lines[u];
				SeGraphNode* const node = line.m_pNode;
				const unsigned int flags = node->m_nodeFlags;
				if (((~flags & kFlags_Excluded) | (flags & (SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) == ((SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) | kFlags_Excluded))
				{
					// active: open it; its own entry follows its children (post-order)
					activate.PushBack(end);
					activate.PushBack(u);
					end = u + line.m_uLineCount;
					line.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount();
					line.m_uTransformNodeCount = Cache::ms_tNodeManipulation2.GetActiveCount();
					if ((flags & SeNodeBaseFlag_Transform) != 0)
					{
						if ((flags & SeNodeBaseFlag_InUpdateCache) == 0)
						{
							Cache::ms_tNodeManipulation2.Insert(node);
						}
						else
						{
							if (Cache::ms_tNodeManipulation2.IsNext(node))
							{
								Cache::ms_tNodeManipulation2.Keep(1);
							}
							else
							{
								Cache::ms_tNodeManipulation2.Insert(node);
							}
						}
					}
					++u;
				}
				else
				{
					// inactive: drop the subtree and deactivate what was active in it
					stack.PushBack(end);
					if (line.m_uUpdateNodeCount != 0)
					{
						Cache::ms_tNodeManipulation1.Remove(line.m_uUpdateNodeCount);
					}
					if (line.m_uTransformNodeCount != 0)
					{
						Cache::ms_tNodeManipulation2.Remove(line.m_uTransformNodeCount);
					}
					const unsigned int subtreeEnd = u + line.m_uLineCount;
					for (CacheLine* sub = &line; u != subtreeEnd; ++sub, ++u)
					{
						const unsigned int subFlags = sub->m_pNode->m_nodeFlags;
						if ((subFlags & SeNodeBaseFlag_InUpdateCache) != 0)
						{
							sub->m_pNode->m_nodeFlags &= ~SeNodeBaseFlag_InUpdateCache;
							sub->m_uUpdateNodeCount = 0;
							sub->m_uTransformNodeCount = 0;
							if ((subFlags & SeNodeBaseFlag_UpdateActive) != 0)
							{
								sub->m_pNode->OnDeactivateUpdate();
								sub->m_pNode->m_nodeFlags &= ~SeNodeBaseFlag_UpdateActive;
								dirty.m_tWorldTransform.SetBit(u);
							}
						}
					}
					end = stack.BackAndPop();
				}
				// close the active nodes whose subtrees are done
				while (u == end)
				{
					if (activate.m_uSize == 0)
					{
						closed = true;
						break;
					}
					const unsigned int index = activate.m_pData[activate.m_uSize - 1];
					activate.m_uSize -= 2;
					end = activate.m_pData[activate.m_uSize];
					CacheLine& open = lines[index];
					SeGraphNode* const openNode = open.m_pNode;
					const unsigned int openFlags = openNode->m_nodeFlags;
					openNode->m_nodeFlags = openFlags | SeNodeBaseFlag_InUpdateCache;
					if ((openFlags & SeNodeBaseFlag_DisableThisUpdate) == 0)
					{
						if ((openFlags & SeNodeBaseFlag_UpdateActive) == 0)
						{
							dirty.m_tWorldTransform.SetBit(index);
							openNode->OnActivateUpdate();
							openNode->m_nodeFlags |= SeNodeBaseFlag_UpdateActive;
							if ((openFlags & SeNodeBaseFlag_NoUpdateCallback) == 0)
							{
								Cache::ms_tNodeManipulation1.Insert(openNode);
							}
						}
						else if ((openFlags & SeNodeBaseFlag_NoUpdateCallback) == 0)
						{
							if (Cache::ms_tNodeManipulation1.IsNext(openNode))
							{
								Cache::ms_tNodeManipulation1.Keep(1);
							}
							else
							{
								Cache::ms_tNodeManipulation1.Insert(openNode);
							}
						}
						else if (Cache::ms_tNodeManipulation1.IsNext(openNode))
						{
							Cache::ms_tNodeManipulation1.Remove(1);
						}
					}
					else if ((openFlags & SeNodeBaseFlag_UpdateActive) != 0)
					{
						openNode->OnDeactivateUpdate();
						openNode->m_nodeFlags &= ~SeNodeBaseFlag_UpdateActive;
						if (Cache::ms_tNodeManipulation1.IsNext(openNode))
						{
							Cache::ms_tNodeManipulation1.Remove(1);
						}
						dirty.m_tWorldTransform.SetBit(index);
					}
					u = index + open.m_uLineCount;
					open.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uUpdateNodeCount;
					open.m_uTransformNodeCount = Cache::ms_tNodeManipulation2.GetActiveCount() - open.m_uTransformNodeCount;
				}
				if (closed)
				{
					break;
				}
			}

			// the dirty subtree is done: clear its bits and close the lines it ends
			const unsigned int dirtyLine = stack.BackAndPop();
			dirty.m_tUpdate.ClearBits(dirtyLine, lines[dirtyLine].m_uLineCount);
			const unsigned int dirtyEnd = end;
			end = stack.BackAndPop();
			i = dirtyEnd;
			bool finished = false;
			while (i == end)
			{
				if (stack.IsEmpty())
				{
					finished = true;
					break;
				}
				CacheLine& open = lines[stack.BackAndPop()];
				if (Cache::ms_tNodeManipulation1.IsNext(open.m_pNode))
				{
					Cache::ms_tNodeManipulation1.Keep(1);
				}
				open.m_uUpdateNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uUpdateNodeCount;
				open.m_uTransformNodeCount = Cache::ms_tNodeManipulation2.GetActiveCount() - open.m_uTransformNodeCount;
				end = stack.BackAndPop();
			}
			if (finished)
			{
				break;
			}
		}
	}
	Cache::ms_tNodeManipulation1.Apply();
	Cache::ms_tNodeManipulation2.Apply();
	dirty.m_uFlags &= ~2u;
}

// Rebuilds the render list under the lines whose render bit is set (pre-order: a node's entry
// comes before its children's), activating and deactivating rendering as the update pass does,
// then gives every scene its range of the list.
void Cache::DoCleanRender()
{
	CacheManipulation<SeNodeBase*>& edits = Cache::ms_tNodeManipulation1;
	edits.m_pTarget = &Cache::ms_tActiveOnRenderNodeCache;
	edits.Reset();
	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	CacheLine* const lines = SeSceneGraphCache_v2::ms_tCacheLines.m_pData;
	const unsigned int lineCount = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
	SlTPodArray<unsigned int>& stack = Cache::ms_tCacheStack;
	SlTPodArray<unsigned int>& activate = Cache::ms_tActivateStack;
	unsigned int i = 1;
	unsigned int end = lineCount;
	if (lineCount != 1)
	{
		for (;;)
		{
			unsigned int next = dirty.m_tRender.FindNextSetBit(i);
			while (i != next)
			{
				CacheLine& line = lines[i];
				const unsigned int lineEnd = i + line.m_uLineCount;
				if (next < lineEnd)
				{
					if ((line.m_pNode->m_nodeFlags & SeNodeBaseFlag_InRenderCache) == 0)
					{
						dirty.m_tRender.ClearBits(i, line.m_uLineCount);
						i += line.m_uLineCount;
						next = dirty.m_tRender.FindNextSetBit(i);
					}
					else
					{
						stack.PushBack(end);
						stack.PushBack(i);
						end = lineEnd;
						line.m_uRenderNodeCount = edits.GetActiveCount();
						if (edits.IsNext(line.m_pNode))
						{
							edits.Keep(1);
						}
						++i;
					}
				}
				else
				{
					i = lineEnd;
					if (line.m_uRenderNodeCount != 0)
					{
						edits.Keep(line.m_uRenderNodeCount);
					}
				}
				while (i == end && !stack.IsEmpty())
				{
					CacheLine& open = lines[stack.BackAndPop()];
					open.m_uRenderNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uRenderNodeCount;
					end = stack.BackAndPop();
				}
			}
			if (i == SeSceneGraphCache_v2::ms_tCacheLines.m_uSize)
			{
				break;
			}

			stack.PushBack(end);
			stack.PushBack(i);
			end = i + lines[i].m_uLineCount;
			unsigned int u = i;
			bool closed = false;
			while (u != end)
			{
				CacheLine& line = lines[u];
				SeGraphNode* const node = line.m_pNode;
				const unsigned int flags = node->m_nodeFlags;
				if (((~flags & kFlags_Excluded) | (flags & (SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender))) == ((SeNodeBaseFlag_InGraph | SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender) | kFlags_Excluded))
				{
					activate.PushBack(end);
					activate.PushBack(u);
					end = u + line.m_uLineCount;
					line.m_uRenderNodeCount = edits.GetActiveCount();
					if ((flags & SeNodeBaseFlag_DisableThisRender) == 0)
					{
						if ((flags & SeNodeBaseFlag_RenderActive) == 0)
						{
							dirty.m_tWorldTransform.SetBit(u);
							node->OnActivateRender();
							node->m_nodeFlags |= SeNodeBaseFlag_RenderActive;
							if ((flags & SeNodeBaseFlag_NoRenderCallback) == 0)
							{
								edits.Insert(node);
							}
						}
						else if ((flags & SeNodeBaseFlag_NoRenderCallback) == 0)
						{
							if (edits.IsNext(node))
							{
								edits.Keep(1);
							}
							else
							{
								edits.Insert(node);
							}
						}
						else if (edits.IsNext(node))
						{
							edits.Remove(1);
						}
					}
					else if ((flags & SeNodeBaseFlag_RenderActive) != 0)
					{
						node->OnDeactivateRender();
						node->m_nodeFlags &= ~SeNodeBaseFlag_RenderActive;
						if (edits.IsNext(node))
						{
							edits.Remove(1);
						}
					}
					++u;
				}
				else
				{
					stack.PushBack(end);
					if (line.m_uRenderNodeCount != 0)
					{
						edits.Remove(line.m_uRenderNodeCount);
					}
					const unsigned int subtreeEnd = u + line.m_uLineCount;
					for (CacheLine* sub = &line; u != subtreeEnd; ++sub, ++u)
					{
						SeGraphNode* const subNode = sub->m_pNode;
						const unsigned int subFlags = subNode->m_nodeFlags;
						if ((subFlags & SeNodeBaseFlag_InRenderCache) != 0)
						{
							subNode->m_nodeFlags = subFlags & ~SeNodeBaseFlag_InRenderCache;
							sub->m_uRenderNodeCount = 0;
							if ((subFlags & SeNodeBaseFlag_RenderActive) != 0)
							{
								subNode->OnDeactivateRender();
								subNode->m_nodeFlags &= ~SeNodeBaseFlag_RenderActive;
							}
						}
					}
					end = stack.BackAndPop();
				}
				while (u == end)
				{
					if (activate.m_uSize == 0)
					{
						closed = true;
						break;
					}
					const unsigned int index = activate.m_pData[activate.m_uSize - 1];
					activate.m_uSize -= 2;
					end = activate.m_pData[activate.m_uSize];
					lines[index].m_pNode->m_nodeFlags |= SeNodeBaseFlag_InRenderCache;
					u = index + lines[index].m_uLineCount;
					lines[index].m_uRenderNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - lines[index].m_uRenderNodeCount;
				}
				if (closed)
				{
					break;
				}
			}

			const unsigned int dirtyLine = stack.BackAndPop();
			dirty.m_tRender.ClearBits(dirtyLine, lines[dirtyLine].m_uLineCount);
			const unsigned int dirtyEnd = end;
			end = stack.BackAndPop();
			i = dirtyEnd;
			bool finished = false;
			while (i == end)
			{
				if (stack.IsEmpty())
				{
					finished = true;
					break;
				}
				CacheLine& open = lines[stack.BackAndPop()];
				open.m_uRenderNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - open.m_uRenderNodeCount;
				end = stack.BackAndPop();
			}
			if (finished)
			{
				break;
			}
		}
	}

	// each scene's range of the render list
	unsigned int position = 0;
	for (unsigned int line = 1; line != SeSceneGraphCache_v2::ms_tCacheLines.m_uSize; line += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[line].m_uLineCount)
	{
		SeGraphNode* const scene = SeSceneGraphCache_v2::ms_tCacheLines.m_pData[line].m_pNode;
		static_cast<SeInstanceSceneNode*>(scene)->m_renderBegin = position;
		position += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[line].m_uRenderNodeCount;
		static_cast<SeInstanceSceneNode*>(scene)->m_renderEnd = position;
	}
	edits.Apply();
	dirty.m_uFlags &= ~4u;
}

// The cache as XML, in sections: 0 the header and every node, 1 the update list, 2 the world
// transform updates, 3 the render list, the lines' add versions and the end.
void Cache::DebugDump(unsigned int section)
{
	switch (section)
	{
	case 0:
	{
		SlDebugPrintfNoLevel("<?xml version=\"1.0\" encoding=\"utf-16\"?><SceneGraph>\r\n");
		SlDebugPrintfNoLevel("<platform>%s</platform>\r\n", "PcDx9");
		SlDebugPrintfNoLevel("<nodes>\r\n");
		SeSceneManager* const manager = SeSceneManager::ms_pSE_RTTI_SINGLETON;
		manager->m_instanceLock.Lock();
		++manager->m_instanceWalks;
		const SeManagedNodeMap::const_iterator end = manager->m_pInstances->end();
		for (SeManagedNodeMap::const_iterator it = manager->m_pInstances->begin(); it != end; ++it)
		{
			DebugDumpNode(static_cast<SeGraphNode*>(it->second));
		}
		--manager->m_instanceWalks;
		manager->m_instanceLock.Unlock();
		SlDebugPrintfNoLevel("</nodes>\r\n");
		Cache::ms_bDumpSceneGraph = true;
		break;
	}
	case 1:
		SlDebugPrintfNoLevel("<updatingNodes>\r\n");
		for (unsigned int i = 0; i < Cache::ms_tActiveOnUpdateNodeCache.m_uSize; ++i)
		{
			SlDebugPrintfNoLevel("<unsignedInt>%u</unsignedInt>", Cache::ms_tActiveOnUpdateNodeCache.m_pData[i]);
			if ((i & 0x1F) == 0x1F)
			{
				SlDebugPrintfNoLevel("\r\n");
			}
		}
		SlDebugPrintfNoLevel("</updatingNodes>\r\n");
		break;
	case 2:
	{
		SlDebugPrintfNoLevel("<worldTransformUpdateNodes>\r\n");
		const SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
		const unsigned int lineCount = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
		SeNodeBase** transform = Cache::ms_tActiveTransformNodeCache.m_pData;
		unsigned int i = 1;
		if (lineCount != 1)
		{
			do
			{
				const unsigned int next = dirty.m_tWorldTransform.FindNextSetBit(i);
				if (lineCount <= next)
				{
					break;
				}
				while (i != next)
				{
					// into the subtrees that contain the dirty line, past each node's own entry
					const CacheLine* line = &SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i];
					while (next < line->m_uLineCount + i)
					{
						SeGraphNode* const node = line->m_pNode;
						++i;
						++line;
						if (*transform == node)
						{
							++transform;
						}
						if (i == next)
						{
							break;
						}
					}
					// over the subtrees before it
					for (unsigned int lineEnd = SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uLineCount + i; lineEnd <= next;
						lineEnd = SeSceneGraphCache_v2::ms_tCacheLines.m_pData[lineEnd].m_uLineCount + lineEnd)
					{
						transform += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uTransformNodeCount;
						i = lineEnd;
					}
				}
				SeNodeBase** const end = transform + SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uTransformNodeCount;
				const bool any = transform != end;
				for (; transform != end; ++transform)
				{
					SlDebugPrintfNoLevel("<unsignedInt>%u</unsignedInt>", *transform);
				}
				if (any)
				{
					SlDebugPrintfNoLevel("\r\n");
				}
				i += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uLineCount;
			} while (i != lineCount);
		}
		SlDebugPrintfNoLevel("</worldTransformUpdateNodes>\r\n");
		break;
	}
	case 3:
		SlDebugPrintfNoLevel("<renderingNodesLists>\r\n");
		SlDebugPrintfNoLevel("<ArrayOfUnsignedInt>\r\n");
		for (unsigned int i = 0; i < Cache::ms_tActiveOnRenderNodeCache.m_uSize; ++i)
		{
			SlDebugPrintfNoLevel("<unsignedInt>%u</unsignedInt>", Cache::ms_tActiveOnRenderNodeCache.m_pData[i]);
			if ((i & 0x1F) == 0x1F)
			{
				SlDebugPrintfNoLevel("\r\n");
			}
		}
		SlDebugPrintfNoLevel("</ArrayOfUnsignedInt>\r\n");
		SlDebugPrintfNoLevel("</renderingNodesLists>\r\n");
		SlDebugPrintfNoLevel("<nodeTimes>\r\n");
		for (unsigned int i = 1; i < SeSceneGraphCache_v2::ms_tCacheLines.m_uSize; ++i)
		{
			SlDebugPrintfNoLevel("<NodeTime><Id>%u</Id><AddTime>%u</AddTime></NodeTime>\r\n", SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_pNode,
				SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uAddedVersion);
		}
		SlDebugPrintfNoLevel("</nodeTimes>\r\n");
		SlDebugPrintfNoLevel("</SceneGraph>\r\n");
		Cache::ms_bDumpSceneGraph = false;
		break;
	}
}

// Not in the original: the node pass's input group (SeTickRate.h), and a measuring switch.
namespace
{
	// The node classes updated at every fast tick: those whose state the racers or the race meet (the scenery
	// animators and their streams move collision the racers hit; the cameo hazards; the collision nodes; the item
	// boxes; the triggers; the timelines and the waves, which drive them; the respots). Each steps by the clock's frame
	// time. Those that only show the game too, as each stamps its state with the tick for the display frames that move
	// it on: the particles, the screen's effects, the mini map; and the light volumes and cube maps, which answer a
	// change or a request. The rest update at the 60 Hz tick: the audio nodes and the traffic's manager (it starts and
	// fades the engines' sounds: Wwise's frames), and any class not listed.
	const char* const kSceneNodes_FastClasses[] =
	{
		"SeInstanceAnimatorNode",
		"SeInstanceAnimationStreamNode",
		"CameoObjectInstanceNode",
		"SeInstanceCollisionNode",
		"WeaponPodInstanceNode",
		"TriggerPhantomInstanceNode",
		"SeInstanceTimelineNode",
		"SeInstanceTimeLineEventNode",
		"SeInstanceTimeLineFlowControlEvent",
		"WaveGenInstanceNode",
		"TidalWaveGenInstanceNode",
		"SurfaceWaveSwapInstanceNode",
		"SeInstanceParticleSystemNode",
		"SeInstanceParticleReferenceNode",
		"SeInstanceParticleParamsNode",
		"SeInstanceTimeLinePerformAction",
		"CatchupRespotInstanceNode",
		"DistanceRespotInstanceNode",
		"ASNInstanceScreenFadeNode",
		"ScreenPortalSgNode",
		"ScreenSplashSgNode",
		"MiniMap::InstanceNode",
		"SeGiInstanceCameraVolume",
		"SeInstanceCubeMapRendererNode",
		"SeInstanceDynamicCubeMapRendererNode",
	};

	bool SceneNodes_Fast(SeNodeBase* node)
	{
		static std::map<const SE_RTTI*, bool> classes;
		const SE_RTTI* const rtti = node->GetSE_RTTI();
		const std::map<const SE_RTTI*, bool>::const_iterator found = classes.find(rtti);
		if (found != classes.end())
		{
			return found->second;
		}
		bool fast = false;
		for (unsigned int i = 0; i < sizeof(kSceneNodes_FastClasses) / sizeof(kSceneNodes_FastClasses[0]); ++i)
		{
			if (rtti != 0 && rtti->m_pName != 0 && strcmp(rtti->m_pName, kSceneNodes_FastClasses[i]) == 0)
			{
				fast = true;
			}
		}
		classes[rtti] = fast;
		return fast;
	}

	// SART_NODEPROFILE=<file>: each class's updates a 60 Hz tick and their time, written every 600 ticks
	struct SceneNodes_ClassTime
	{
		unsigned long long m_count;
		double m_ms;
	};
	const char* const g_SceneNodes_ProfilePath = getenv("SART_NODEPROFILE");
	std::map<std::string, SceneNodes_ClassTime> g_SceneNodes_Times;
	unsigned int g_SceneNodes_Passes = 0;

	inline void SceneNodes_Update(SeNodeBase* node)
	{
		if (g_SceneNodes_ProfilePath == 0 || g_SceneNodes_ProfilePath[0] == 0)
		{
			node->OnUpdate();
			return;
		}
		const std::chrono::high_resolution_clock::time_point start = std::chrono::high_resolution_clock::now();
		node->OnUpdate();
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - start).count();
		const char* const name = node->GetSE_RTTI()->m_pName;
		SceneNodes_ClassTime& entry = g_SceneNodes_Times[name != 0 ? name : "?"];
		++entry.m_count;
		entry.m_ms += ms;
	}

	void SceneNodes_ProfilePass()
	{
		if (g_SceneNodes_ProfilePath == 0 || g_SceneNodes_ProfilePath[0] == 0 || ++g_SceneNodes_Passes % 600 != 0)
		{
			return;
		}
		FILE* const file = fopen(g_SceneNodes_ProfilePath, "w");
		if (file == 0)
		{
			return;
		}
		double total = 0.0;
		for (std::map<std::string, SceneNodes_ClassTime>::const_iterator it = g_SceneNodes_Times.begin(); it != g_SceneNodes_Times.end(); ++it)
		{
			total += it->second.m_ms;
		}
		fprintf(file, "60 Hz ticks %u, %.4f ms a tick\n", g_SceneNodes_Passes, total / g_SceneNodes_Passes);
		for (std::map<std::string, SceneNodes_ClassTime>::const_iterator it = g_SceneNodes_Times.begin(); it != g_SceneNodes_Times.end(); ++it)
		{
			fprintf(file, "%-48s %10.2f a tick %8.4f ms a tick\n", it->first.c_str(),
				static_cast<double>(it->second.m_count) / g_SceneNodes_Passes, it->second.m_ms / g_SceneNodes_Passes);
		}
		fclose(file);
	}
}

void Cache::UpdateNodes()
{
	if (Cache::ms_bDumpSceneGraph)
	{
		SlDebugPrintfNoLevel("<updatingNodes>\r\n");
		for (unsigned int i = 0; i < Cache::ms_tActiveOnUpdateNodeCache.m_uSize; ++i)
		{
			SlDebugPrintfNoLevel("<unsignedInt>%u</unsignedInt>", Cache::ms_tActiveOnUpdateNodeCache.m_pData[i]);
			if ((i & 0x1F) == 0x1F)
			{
				SlDebugPrintfNoLevel("\r\n");
			}
		}
		SlDebugPrintfNoLevel("</updatingNodes>\r\n");
	}
	SlTPodArray<SeNodeBase*>& nodes = Cache::ms_tActiveOnUpdateNodeCache;
	SeNodeBase** const end = nodes.end();
	if (SeTickRate::TicksPerBaseTick() <= 1)
	{
		for (SeNodeBase** node = nodes.begin(); node != end; ++node)
		{
			SceneNodes_Update(*node);
		}
		SceneNodes_ProfilePass();
		return;
	}
	// Not in the original: the window manager updates at every fast tick (SeWindowManager::OnUpdate). The input
	// group's nodes update at each, with the clock's fast view; the rest at the 60 Hz tick's last, with its base view.
	// The animation jobs the last pass queued are waited for and their scratch memory freed first (once a display
	// frame in the original, which evaluated once a 60 Hz tick).
	SlAnimManager::EndSync();
	for (SeNodeBase** node = nodes.begin(); node != end; ++node)
	{
		if (SceneNodes_Fast(*node))
		{
			SceneNodes_Update(*node);
			if (!SeTickRate::IsBaseTick())
			{
				++SeTickRate::g_statFastTickNodes;
			}
		}
	}
	SeTickRate::TickPart held(SeTickRate::kPart_Held);
	if (held.m_runs != 0)
	{
		for (SeNodeBase** node = nodes.begin(); node != end; ++node)
		{
			if (!SceneNodes_Fast(*node))
			{
				SceneNodes_Update(*node);
				++SeTickRate::g_statHeldNodes;
			}
		}
		SceneNodes_ProfilePass();
	}
}

void Cache::UpdateWorldTransforms()
{
	if (Cache::ms_bDumpSceneGraph)
	{
		DebugDump(2);
	}
	const SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	const unsigned int lineCount = SeSceneGraphCache_v2::ms_tCacheLines.m_uSize;
	SeNodeBase** transform = Cache::ms_tActiveTransformNodeCache.m_pData;
	unsigned int i = 1;
	if (lineCount != 1)
	{
		do
		{
			const unsigned int next = dirty.m_tWorldTransform.FindNextSetBit(i);
			if (lineCount <= next)
			{
				break;
			}
			while (i != next)
			{
				// into the subtrees that contain the dirty line, past each node's own entry
				const CacheLine* line = &SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i];
				while (next < line->m_uLineCount + i)
				{
					SeGraphNode* const node = line->m_pNode;
					++i;
					++line;
					if (*transform == node)
					{
						++transform;
					}
					if (i == next)
					{
						break;
					}
				}
				// over the subtrees before it
				for (unsigned int lineEnd = SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uLineCount + i; lineEnd <= next;
					lineEnd = SeSceneGraphCache_v2::ms_tCacheLines.m_pData[lineEnd].m_uLineCount + lineEnd)
				{
					transform += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uTransformNodeCount;
					i = lineEnd;
				}
			}
			SeNodeBase** const end = transform + SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uTransformNodeCount;
			for (; transform != end; ++transform)
			{
				static_cast<SeInstanceTransformNode*>(*transform)->OnUpdateWorldTransform();
			}
			i += SeSceneGraphCache_v2::ms_tCacheLines.m_pData[i].m_uLineCount;
		} while (i != lineCount);
	}
	SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.ClearAllBits();
}

template class SlTPodArray<SeNodeBase*>;
template class SeSceneGraphCache_v2::CacheManipulation<SeNodeBase*>;
template class SlTBitArray<unsigned int>;

void SeSceneGraphCache_v25::RenderCache::Reset()
{
}

void SeSceneGraphCache_v25::RenderCache::ReAllocateMemory()
{
}
