#include "SeNodeBase.h"
#include "SeRTTI.h"
#include "SeApp.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SeResource/Common/SeFile.h"
#include "SeMessageManager.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeWorkspace/Common/SeWorkspace.h"
#include "SeMessageManagerTypes.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeNodeBase_ExtraData.h"
#include "SeAttribute.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SlCore/Common/SlMutex.h"
#include "SeTArray.h"
#include "SeLimbo.h"
#include "SlCore/PcDx9/SlClock.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlSystemTimeFields.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeNodeRelease.h"
#include "SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"
#include <string.h>
#include <windows.h>

// The project and workspace that new nodes belong to are per thread.
// Deleting a node (unless it is a static node, flag 0x80) removes its extra data, unregisters it unless
// flag 0x1000 is set, frees its name (an array) and clears its id. Destroying a node runs its own
// OnDelete and SeNodeBase's, then deletes it unless it is static.
// The owners are in the thread's SlThreadLocalStorage.

namespace
{
	const unsigned int kNodeDefaultFlags = SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate |
		SeNodeBaseFlag_NoRenderCallback | SeNodeBaseFlag_NoUpdateCallback;
	const unsigned int kStampLength = 8;

	// what the flags mean is not known
	const unsigned int kAttributeFlags_Unknown810000 = 0x810000;
}

// SetNameWithTimestampInternal gives the node a unique name: the given name followed by "[xxxxxxxx]", the
// next value of a file-wide eight-letter counter ("aaaaaaaa" counting a..z with a carry into the next
// letter); its id is the given hash continued (FNV-1) over the suffix. The constructor clears the node:
// flags 0x2107 (current and edit), no id (-1), a zero reference count (set atomically), no name.

int SeNodeBase::ms_SystemIsInEditMode = 0;  // 0x00BC3D04
SlSceneLock SeNodeBase::s_NodesRequiringResolvingListMutex;  // 0x00BC3D08
// not in the original: the scene's lock is made here, before any thread starts (a static in a function has no guard
// against two threads: /Zc:threadSafeInit-)
static const SlMutex& g_SeNodeBase_SceneLock = SlSceneLock_Get();
unsigned int g_SeProject_TypeHash = FnvHashString("SeProject");  // 0x00BC3D24

char scTimeStamp[kStampLength] = { 'a', 'a', 'a', 'a', 'a', 'a', 'a', 'a' };  // 0x00AF0034

// the nodes still to resolve (not owned; grows one at a time)
Se_TPointerArray<SeNodeBase> s_NodesRequiringResolving;  // 0x00AF003C

// the file (project, workspace) the nodes made on this thread belong to
void SeNodeBase::SetOwnerFile(SeFile* file)
{
	g_tlsThreadLocalStorage.m_pOwnerFile = file;
}

void SeNodeBase::SetOwnerProject(SeProject* project)
{
	g_tlsThreadLocalStorage.m_pOwnerProject = project;
}

void SeNodeBase::SetOwnerWorkspace(SeWorkspace* workspace)
{
	g_tlsThreadLocalStorage.m_pOwnerWorkspace = workspace;
}

// a new node registers with the thread's owner (Register): the resource being loaded, except for a
// project while there is a workspace; else the project, else the workspace.
void SeNodeBase::RegisterWithOwnerResource()
{
	SeNodeBase* owner;
	if (g_tlsThreadLocalStorage.m_pOwnerFile != 0
		&& (DerivesFrom(g_SeProject_TypeHash) == 0 || g_tlsThreadLocalStorage.m_pOwnerWorkspace == 0))
	{
		owner = g_tlsThreadLocalStorage.m_pOwnerFile;
	}
	else
	{
		owner = g_tlsThreadLocalStorage.m_pOwnerProject;
		if (owner == 0)
		{
			owner = g_tlsThreadLocalStorage.m_pOwnerWorkspace;
		}
	}
	if (owner != 0 && owner != this)
	{
		owner->Register(this, 0);
	}
}

// The unresolved array emptied under the node lock (GameManager::OnUpdate, between levels): its
// storage freed unless the array does not own it, the count and capacity cleared.
void SeNodeBase::ClearResolveList()
{
	const SlMutexLock lock(s_NodesRequiringResolvingListMutex);
	SeNodeBase** const nodes = s_NodesRequiringResolving.m_ppItems;
	if (nodes != 0 && (s_NodesRequiringResolving.m_flags & kSeTArray_BorrowedStorage) == 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(nodes, 1);
		s_NodesRequiringResolving.m_ppItems = 0;
	}
	s_NodesRequiringResolving.m_count = 0;
	s_NodesRequiringResolving.m_capacity = 0;
}

SeNodeBase::~SeNodeBase()
{
	if (m_pName != 0)
	{
		operator delete[](m_pName);
		m_pName = 0;
	}
	if (m_pTag != 0)
	{
		operator delete[](m_pTag);
		m_pTag = 0;
	}
}

// The limbo's waiting arrays get room for 0x8000 nodes each up front.
void SeLimbo::PreAllocate()
{
	for (int i = 0; i < 3; ++i)
	{
		m_waiting[i].Reserve(32768);
	}
}

// the node's name becomes a copy of the given one without its leading blanks and control characters and its uid the
// name's FNV-1 hash. With reregister set the node is unregistered first and registered again after. Without a name
// (or with nothing left of it) the name is freed and the uid cleared. A file resource (flag 0x80) keeps its name and
// says so.
void SeNodeBase::SetUidName(const char* name, unsigned int reregister)
{
	const unsigned int flags = m_nodeFlags;
	if ((flags & SeNodeBaseFlag_FromFile) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeNodeBase.cpp", 462);
		SlDebugPrintf(SlDebugLevel_Error, "SeNodeBase::SetUidName called on a file resource ( File resource names cannot be changed )! Current Name:%s Attempted to Change to :%s",
			GetName(), name != 0 ? name : "NULL Name");
		return;
	}
	if (name == 0)
	{
		if ((flags & SeNodeBaseFlag_InLimbo) == 0 && reregister != 0)
		{
			UnRegisterNode();
		}
		char* const old = m_pName;
		if (old != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(old, 1);
		}
	}
	else
	{
		size_t size = strlen(name) + 1;
		while (*name < '!' && size != 0)
		{
			++name;
			--size;
		}
		if (size != 0)
		{
			if (reregister != 0)
			{
				UnRegisterNode();
			}
			if (m_pName != 0)
			{
				MemFreeTemp(m_pName);
			}
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			char* const buffer = static_cast<char*>(g_pGlobalAllocator->Alloc(static_cast<unsigned int>(size), 4, 1, 0));
			m_pName = buffer;
			memcpy(m_pName, name, size);
			m_uid = HashName(m_pName, kFnvOffsetBasis);
			if (reregister != 0)
			{
				RegisterNode();
			}
			return;
		}
		if ((flags & SeNodeBaseFlag_InLimbo) == 0 && reregister != 0)
		{
			RegisterNode();
		}
		if (m_pName != 0)
		{
			MemFreeTemp(m_pName);
		}
	}
	m_pName = 0;
	m_uid = 0xFFFFFFFF;
}

void SeNodeBase::SetNameWithTimestampInternal(const char* name, unsigned int hash)
{
	char* const old = m_pName;
	if (old != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(old, 1);
	}
	const size_t length = strlen(name);
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	char* const buffer = static_cast<char*>(g_pGlobalAllocator->Alloc(static_cast<unsigned int>(length + 11), 4, 1, 0));
	m_pName = buffer;
	memcpy(m_pName, name, length);
	char* const suffix = m_pName + length;
	suffix[0] = '[';
	bool carry = true;
	for (unsigned int i = 0; i < kStampLength; ++i)
	{
		char letter = static_cast<char>(scTimeStamp[i] + carry);
		carry = letter == '{';
		if (letter == '{')
		{
			letter = 'a';
		}
		scTimeStamp[i] = letter;
		suffix[1 + i] = letter;
	}
	suffix[9] = ']';
	suffix[10] = '\0';
	for (const char* c = m_pName + length; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<unsigned int>(static_cast<int>(*c));
	}
	m_uid = hash;
}

// the node's tag becomes a copy of the given one without its leading blanks and
// control characters (none when nothing is left); a file resource (flag 0x80) keeps its tag and
// says so.
void SeNodeBase::SetTag(const char* tag)
{
	if ((m_nodeFlags & SeNodeBaseFlag_FromFile) != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeNodeBase.cpp", 668);
		SlDebugPrintf(SlDebugLevel_Error, "SeNodeBase::SetTag called on a file resource ( File resource names cannot be changed )! Current Name:%s Attempted to Change to :%s",
			GetTag(), tag != 0 ? tag : "NULL Name");
		return;
	}
	char* const old = m_pTag;
	if (old != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(old, 1);
	}
	if (tag != 0)
	{
		size_t size = strlen(tag) + 1;
		while (*tag < '!')
		{
			if (size == 0)
			{
				break;
			}
			++tag;
			--size;
		}
		if (size != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			char* const buffer = static_cast<char*>(g_pGlobalAllocator->Alloc(static_cast<unsigned int>(size), 4, 1, 0));
			m_pTag = buffer;
			memcpy(m_pTag, tag, size);
			return;
		}
	}
	m_pTag = 0;
}

int SeLimbo::HasNodes() const
{
	return m_waiting[0].GetSize() != 0 || m_waiting[1].GetSize() != 0 || m_waiting[2].GetSize() != 0 || m_busy.GetSize() != 0;
}

SeNodeBase::SeNodeBase()
	: m_unknown4(0)
	, m_uid(0xFFFFFFFF)
{
	m_pOwner = 0;
	m_unknown3C = 0;
	m_nodeFlags = kNodeDefaultFlags;
	m_editFlags = kNodeDefaultFlags;
	m_pName = 0;
	m_pTag = 0;
	m_fileClassSize = 0;
	m_cacheIndex = 0;
	m_refCount.Set(0);
}

void SeNodeBase::OnDelete()
{
	RemoveAllExtraData();
	const unsigned int flags = m_nodeFlags;
	if ((flags & SeNodeBaseFlag_FromFile) != 0)
	{
		return;
	}
	if ((flags & SeNodeBaseFlag_InLimbo) == 0)
	{
		UnRegisterNode();
	}
	char* const name = m_pName;
	if (name != 0)
	{
		// the array delete (the allocator's Free with 1)
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(name, 1);
	}
	m_pName = 0;
	m_uid = 0xFFFFFFFF;
}

// a node's name becomes a copy of the given one (the old copy freed) and its hash the
// name's FNV-1; without a name the node takes its class's name (of its SE_RTTI) with a time stamp.
void SeNodeBase::SetNameInternal(const char* name)
{
	if (name == 0)
	{
		const char* const className = GetSE_RTTIPtr()->m_pName;
		unsigned int hash = kFnvOffsetBasis;
		for (const char* c = className; *c != 0; ++c)
		{
			hash = hash * kFnvPrime ^ static_cast<int>(*c);
		}
		SetNameWithTimestampInternal(className, hash);
		return;
	}
	char* const old = m_pName;
	if (old != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(old, 1);
	}
	const size_t size = strlen(name) + 1;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	char* const buffer = static_cast<char*>(g_pGlobalAllocator->Alloc(static_cast<unsigned int>(size), 4, 1, 0));
	m_pName = buffer;
	memcpy(m_pName, name, size);
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = m_pName; *c != 0; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	m_uid = hash;
}

// the string gets "[hours.minutes.seconds.day.month.year.counter]" (UTC, the
// performance counter's low word). SlClock::GetSystemTime returns the fraction of the second, then
// seconds, minutes, hours, month, year, day of the week and day; the seconds are printed as the
// integer seconds plus the fraction.
void SeNodeBase::AppendTimeStamp(SlStringT<char>& name)
{
	SlStringT<char> stamp;
	const SlSystemTimeFields time = SlClock::GetSystemTime(true);
	LARGE_INTEGER counter;
	counter.QuadPart = 0;
	QueryPerformanceCounter(&counter);
	stamp.Sprintf("[%02d.%02d.%2.4f.%02d.%02d.%04d.%u]", time.m_hours, time.m_minutes, static_cast<double>(static_cast<float>(time.m_seconds) + time.m_fraction),
		time.m_day, time.m_month, time.m_year, counter.LowPart);
	name += stamp;
}

SeAttribute* SeAttribute::FindAttributeName(unsigned int hash, SeAttribute* from)
{
	if (from == 0)
	{
		from = this;
	}
	if (from->m_name.GetHash() == hash)
	{
		return from;
	}
	for (unsigned int i = 0; i < from->m_children.GetSize(); ++i)
	{
		SeAttribute* const found = FindAttributeName(hash, from->m_children[i]);
		if (found != 0)
		{
			return found;
		}
	}
	return 0;
}

// a node's flags changed: the scene graph cache marks what depends on the changed flags dirty:
// the whole graph (every line) for kChanged_Graph, or just this node's line for the update lists (kChanged_Update) and
// the render list (kChanged_Render)
void SeNode_OnFlagsChanged(SeNodeBase* node, unsigned int oldFlags, unsigned int newFlags)
{
	const unsigned int kChanged_Graph = SeNodeBaseFlag_Suspended | SeNodeBaseFlag_NeedsToBeResolved | SeNodeBaseFlag_ExcludeFromCache;
	const unsigned int kChanged_Update = SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_DisableThisUpdate | SeNodeBaseFlag_Destroying |
			SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_NoUpdateCallback | SeNodeBaseFlag_InGraph |
			SeNodeBaseFlag_NeedsToBeResolved | SeNodeBaseFlag_ExcludeFromCache;
	const unsigned int kChanged_Render = SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_DisableThisRender | SeNodeBaseFlag_NoRenderCallback |
			SeNodeBaseFlag_Destroying | SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_InGraph |
			SeNodeBaseFlag_NeedsToBeResolved | SeNodeBaseFlag_ExcludeFromCache;

	const unsigned int changed = oldFlags ^ newFlags;
	unsigned int dirty = 0;
	if ((changed & kChanged_Graph) != 0)
	{
		dirty |= 1;
	}
	if ((changed & kChanged_Update) != 0)
	{
		dirty |= 2;
	}
	if ((changed & kChanged_Render) != 0)
	{
		dirty |= 4;
	}
	if (dirty != 0)
	{
		SeSceneGraphCache_v2::DirtyState(node, dirty);
	}
}

// A node that has to wait for others to load: under the node lock it joins the unresolved array
// (once) and takes the unresolved flag (0x10000000).
void SeNodeBase::AddToResolveList(SeNodeBase* node)
{
	const SlMutexLock lock(s_NodesRequiringResolvingListMutex);
	if (s_NodesRequiringResolving.GetSize() == 0 || s_NodesRequiringResolving.m_ppItems != 0)
	{
		unsigned int index = 0xFFFFFFFF;
		for (unsigned int j = 0; j < s_NodesRequiringResolving.GetSize(); ++j)
		{
			if (node == s_NodesRequiringResolving[j])
			{
				index = j;
				break;
			}
		}
		if (index != 0xFFFFFFFF)
		{
			return;
		}
	}
	s_NodesRequiringResolving.Add(node);
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_NeedsToBeResolved, 0);
}

// A node that no longer waits to be resolved: under the node lock it leaves the unresolved array
// (the last element takes its place) and loses its unresolved flag (0x10000000), as ResolveNodes
// does for the nodes it resolves.
void SeNodeBase::RemoveFromResolveList(SeNodeBase* node)
{
	s_NodesRequiringResolvingListMutex.Lock();
	if (s_NodesRequiringResolving.GetSize() == 0 || s_NodesRequiringResolving.m_ppItems != 0)
	{
		unsigned int index = 0xFFFFFFFF;
		for (unsigned int j = 0; j < s_NodesRequiringResolving.GetSize(); ++j)
		{
			if (node == s_NodesRequiringResolving[j])
			{
				index = j;
				break;
			}
		}
		if (index != 0xFFFFFFFF)
		{
			if (s_NodesRequiringResolving.GetSize() == 0 || s_NodesRequiringResolving.m_ppItems != 0)
			{
				s_NodesRequiringResolving[index] = s_NodesRequiringResolving[s_NodesRequiringResolving.GetSize() - 1];
				s_NodesRequiringResolving[s_NodesRequiringResolving.GetSize() - 1] = 0;
				--s_NodesRequiringResolving.m_count;
			}
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_NeedsToBeResolved);
		}
	}
	s_NodesRequiringResolvingListMutex.Unlock();
}

// under the node lock, the unresolved nodes (a Se_TPointerArray: count, capacity, growth
// step 1, the nodes) are offered their resolve from the last; one that resolves (1) leaves the array (the
// last element takes its place) and loses its unresolved flag (0x10000000); the pass repeats while any
// resolved. Not in the original: the lock (the whole scene's now) is let go after each node, or the main thread would
// wait for the whole pass; the array is read again with it, as another thread may have taken nodes out meanwhile.
void SeNodeBase::ResolveNodes()
{
	int resolved;
	do
	{
		int i = 0;
		{
			const SlMutexLock lock(s_NodesRequiringResolvingListMutex);
			i = static_cast<int>(s_NodesRequiringResolving.GetSize()) - 1;
		}
		resolved = 0;
		if (i < 0)
		{
			break;
		}
		do
		{
			const SlMutexLock lock(s_NodesRequiringResolvingListMutex);
			const int last = static_cast<int>(s_NodesRequiringResolving.GetSize()) - 1;
			if (i > last)
			{
				i = last;
			}
			SeNodeBase* const node = i >= 0 ? s_NodesRequiringResolving.m_ppItems[i] : 0;
			if (node != 0)
			{
				const int result = node->OnPostLoadResolve();
				if (result == 1)
				{
					int index = -1;
					if (s_NodesRequiringResolving.GetSize() == 0 || s_NodesRequiringResolving.m_ppItems != 0)
					{
						for (unsigned int j = 0; j < s_NodesRequiringResolving.GetSize(); ++j)
						{
							if (node == s_NodesRequiringResolving[j])
							{
								index = static_cast<int>(j);
								break;
							}
						}
					}
					if (index != -1)
					{
						if (s_NodesRequiringResolving.GetSize() == 0 || s_NodesRequiringResolving.m_ppItems != 0)
						{
							s_NodesRequiringResolving[index] = s_NodesRequiringResolving[s_NodesRequiringResolving.GetSize() - 1];
							s_NodesRequiringResolving[s_NodesRequiringResolving.GetSize() - 1] = 0;
							--s_NodesRequiringResolving.m_count;
						}
						node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_NeedsToBeResolved);
					}
					resolved = 1;
				}
			}
			--i;
		} while (i >= 0);
	} while (resolved != 0);
}

void SeNodeBase::Resolve()
{
	if ((m_nodeFlags & SeNodeBaseFlag_NeedsToBeResolved) == 0)
	{
		return;
	}
	if (OnPostLoadResolve() == 1)
	{
		RemoveFromResolveList(this);
	}
}

// A node handed to the limbo is marked (0x1000: it is not unregistered again when it is deleted); one
// that says it may go now is marked again (0x4000) and waits in the current waiting array, the others are
// parked with the busy ones.
void SeLimbo::AddNode(SeNodeBase* node)
{
	SlMutexLock lock(m_mutex);
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_InLimbo, 0);
	if (node->OnScheduledForDeletion() == 0)
	{
		m_busy.Add(node);
		return;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_ReadyForDeletion, 0);
	Se_TPointerArray<SeNodeBase>& waiting = m_waiting[m_current];
	waiting.Add(node);
}

void SeNodeBase::OnDestroy()
{
	OnDelete();
	SeNodeBase::OnDelete();
	if ((m_nodeFlags & SeNodeBaseFlag_FromFile) == 0)
	{
		delete this;
	}
}

// the last reference to a node went. One already in the limbo (0x1000) stays there; one
// referenced again meanwhile is taken back (0x1000 cleared); otherwise the node leaves the unresolved
// array, is unregistered and handed to the limbo.
void SeNodeBase::OnRefCount0()
{
	if ((m_nodeFlags & SeNodeBaseFlag_InLimbo) != 0)
	{
		return;
	}
	if (m_refCount.Get() != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_InLimbo);
		return;
	}
	if ((m_nodeFlags & SeNodeBaseFlag_NeedsToBeResolved) != 0)
	{
		RemoveFromResolveList(this);
	}
	UnRegisterNode();
	SeApp::ms_pSingleton->AddNodeToLimbo(this);
}

void SePtrBase::Release()
{
	SeNodeBase* const node = m_pNode;
	if (node != 0)
	{
		node->Release();
		m_pNode = 0;
	}
}

int SeNodeBase::OnPostLoadResolve()
{
	return 1;
}

// a message with a handler goes to it. Otherwise a flag message (with its flag set) adds (type 2)
// or clears (type 3) the flags; an event message (type 4) triggers (event 9), stops the trigger (10) or
// resets (0x13) the node, except in edit mode (bit 2 of the app's flags), or initialises it (0x16).
void SeNodeBase::OnMessage(SeMessageBase* message)
{
	if (message->m_pCallback != 0)
	{
		static_cast<SeMessageCallback*>(message->m_pCallback)->OnMessage(message);
		return;
	}
	if (message->m_group != 0)
	{
		switch (message->m_kind)
		{
		case SeMessageKind_SetNodeFlags:
			ModifyNodeBaseFlags(static_cast<unsigned int>(message->m_value), 0);
			break;
		case SeMessageKind_ClearNodeFlags:
			ModifyNodeBaseFlags(0, static_cast<unsigned int>(message->m_value));
			break;
		}
	}
	if (message->m_kind == SeMessageKind_Node && message->m_pCallback == 0)
	{
		switch (message->m_id)
		{
		case SeMessageId_Trigger:
			if ((SeApp::ms_pSingleton->m_appFlags & SeApp::kAppFlag_EditMode) != 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeNodeBase.cpp", 739);
				SlDebugPrintf(SlDebugLevel_Error, "Attempt to trigger Sg Node %s while in Edit mode Ignored!!", GetName());
				return;
			}
			OnTrigger();
			return;
		case SeMessageId_StopTrigger:
			if ((SeApp::ms_pSingleton->m_appFlags & SeApp::kAppFlag_EditMode) != 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeNodeBase.cpp", 751);
				SlDebugPrintf(SlDebugLevel_Error, "Attempt to stop trigger Sg Node %s while in Edit mode Ignored!!", GetName());
				return;
			}
			OnStopTrigger();
			return;
		case SeMessageId_Reset:
			if ((SeApp::ms_pSingleton->m_appFlags & SeApp::kAppFlag_EditMode) != 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeNodeBase.cpp", 762);
				SlDebugPrintf(SlDebugLevel_Error, "Attempt to reset Sg Node %s while in Edit mode Ignored!!", GetName());
				return;
			}
			OnReset();
			return;
		case SeMessageId_SyncDataFromDef:
			OnSyncDataFromDefinition();
			SyncDataFromDefinitionPlatform();
			return;
		}
	}
}

SeExtraData* SeNodeBase::GetExtraData(unsigned int hash, int create)
{
	SeExtraData* const existing = FindExtraData(hash);
	if (existing != 0)
	{
		return existing;
	}
	if (create == 0)
	{
		return 0;
	}
	SeAttribute* attribute = 0;
	for (const SE_RTTI* rtti = GetSE_RTTIPtr(); rtti != 0; rtti = rtti->m_pParent)
	{
		attribute = const_cast<SE_RTTI*>(rtti)->m_attributes.FindAttributeName(hash, 0);
		if (attribute != 0)
		{
			break;
		}
	}
	if (attribute == 0 || (attribute->m_type.m_uType & kAttributeFlag_Stored) == 0)
	{
		return 0;
	}
	SeExtraData* const data = new (kMemAlloc) SeExtraData(attribute->m_name, attribute->m_type.m_uType, attribute->m_elementSize, attribute->m_pDefaultValue, 0);
	if (data != 0)
	{
		data->SetAttribute(attribute);
		data->m_flags |= kExtraDataFlag_ObjectNotOwned;
		AddExtraDataTail(data);
		if ((attribute->m_type.m_uType & kAttributeFlags_Unknown810000) == 0)
		{
			data->m_flags |= kExtraDataFlag_Unknown2;
		}
	}
	return data;
}

// Empty(i) destroys the nodes of waiting array i (marked 0x400 first), then, under the lock, moves the
// busy nodes that may go now to the waiting arrays and empties array i. Empty(-1) empties all three until
// nothing is left. The busy loop does not look at the node moved into a removed node's place in the same
// pass.
void SeLimbo::Empty(int which)
{
	if (which == -1)
	{
		Empty(0);
		Empty(1);
		Empty(2);
		while (HasNodes())
		{
			Empty(-1);
		}
		return;
	}
	for (unsigned int i = 0; i < m_waiting[which].GetSize(); ++i)
	{
		SeNodeBase* const node = m_waiting[which][i];
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_Destroying, 0);
		m_waiting[which][i]->OnDestroy();
	}
	SlMutexLock lock(m_mutex);
	for (unsigned int i = 0; i < m_busy.GetSize(); ++i)
	{
		if (m_busy[i]->OnScheduledForDeletion() == 1)
		{
			AddNode(m_busy[i]);
			m_busy.Remove(m_busy[i]);
		}
	}
	m_waiting[which].m_count = 0;
}

// Closing empties the limbo until nothing is left, then frees the waiting arrays' storage.
void SeLimbo::Close()
{
	while (HasNodes())
	{
		Empty(-1);
	}
	m_open = 0;
	m_waiting[0].FreeStorage();
	m_waiting[1].FreeStorage();
	m_waiting[2].FreeStorage();
}

// once a frame: the oldest waiting array is emptied and both array indices move on
void SeLimbo::Tick()
{
	Empty(m_emptying);
	m_emptying = (m_emptying + 1) % 3;
	m_current = (m_current + 1) % 3;
}
