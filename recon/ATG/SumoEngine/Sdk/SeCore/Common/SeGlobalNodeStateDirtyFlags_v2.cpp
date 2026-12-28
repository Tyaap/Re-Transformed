// The scene graph cache's memory hooks (the high and low ends of the global heap) and its dirty
// flags (see Libraries/Race/Source/RacingGame/SeSceneGraphCache.h). The same three functions serve other arrays
// whose storage comes and goes with levels (the ramp nodes' serialised arrays, the physics
// library's allocator, the Wwise manager's free hooks).
#include "SeGlobalNodeStateDirtyFlags_v2.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include <vector>

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();

// the cache lines (initialised before the dirty flags)
SlTPodArray<SeSceneGraphCache_v2::CacheLine> SeSceneGraphCache_v2::ms_tCacheLines(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 32);  // 0x00AF0068
SlMutex SeSceneGraphCache_v2::ms_tDirtyLock;
SeSceneGraphCache_v2::DirtyFlags SeSceneGraphCache_v2::ms_tDirtyFlags;  // 0x00BC3E58

namespace
{
	// changes made by other threads during a pass: the state bits and the line (kTransform: its world transform)
	struct LateChange
	{
		unsigned int m_flags;
		unsigned int m_line;
	};
	enum
	{
		kTransform = 0x100
	};
	unsigned long g_passThread;  // the thread of the pass that runs (0: none)
	unsigned int g_passMoves;
	std::vector<LateChange> g_lateChanges;

	// under the lock
	void SetLine(unsigned int flags, unsigned int line)
	{
		SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
		if ((flags & 1) != 0)
		{
			dirty.m_tGraph.SetAllBits();
		}
		if ((flags & 2) != 0)
		{
			dirty.m_tUpdate.SetBit(line);
		}
		if ((flags & 4) != 0)
		{
			dirty.m_tRender.SetBit(line);
		}
		if ((flags & kTransform) != 0)
		{
			dirty.m_tWorldTransform.SetBit(line);
		}
		dirty.m_uFlags |= flags & 7;
	}

	void Change(unsigned int flags, unsigned int line)
	{
		SetLine(flags, line);
		if (g_passThread != 0 && g_passThread != GetCurrentThreadId())
		{
			const LateChange change = { flags, line };
			g_lateChanges.push_back(change);
		}
	}
}

void SeSceneGraphCache_v2::DirtyGraph(const SeGraphNode* parent)
{
	const SlMutexLock lock(ms_tDirtyLock);
	const unsigned int line = parent != 0 ? parent->m_cacheIndex : 0;
	if (parent == 0 || line != 0)
	{
		ms_tDirtyFlags.m_tGraph.SetBit(line);
	}
	ms_tDirtyFlags.m_uFlags |= 1;
	// by another thread during a pass that moves the lines: the bit may go with the pass, so every line is looked at again
	if (g_passThread != 0 && g_passThread != GetCurrentThreadId() && g_passMoves != 0)
	{
		const LateChange change = { 1, 0 };
		g_lateChanges.push_back(change);
	}
}

void SeSceneGraphCache_v2::DirtyState(const SeNodeBase* node, unsigned int flags)
{
	const SlMutexLock lock(ms_tDirtyLock);
	Change(flags, node->m_cacheIndex);
}

void SeSceneGraphCache_v2::DirtyWorldTransform(const SeNodeBase* node)
{
	const SlMutexLock lock(ms_tDirtyLock);
	Change(kTransform, node->m_cacheIndex);
}

void SeSceneGraphCache_v2::BeginPass(unsigned int moves)
{
	const SlMutexLock lock(ms_tDirtyLock);
	g_passThread = GetCurrentThreadId();
	g_passMoves = moves;
	g_lateChanges.clear();
}

void SeSceneGraphCache_v2::EndPass(unsigned int set, unsigned int clear)
{
	const SlMutexLock lock(ms_tDirtyLock);
	ms_tDirtyFlags.m_uFlags = (ms_tDirtyFlags.m_uFlags & ~clear) | set;
	for (unsigned int i = 0; i < g_lateChanges.size(); ++i)
	{
		const LateChange& change = g_lateChanges[i];
		if (g_passMoves == 0)
		{
			SetLine(change.m_flags, change.m_line);
			continue;
		}
		// the line may be another node's by now: every line's state is looked at again (its world transform moved
		// with it)
		if ((change.m_flags & 2) != 0)
		{
			ms_tDirtyFlags.m_tUpdate.SetAllBits();
		}
		if ((change.m_flags & 4) != 0)
		{
			ms_tDirtyFlags.m_tRender.SetAllBits();
		}
		SetLine(change.m_flags & 1, 0);
		ms_tDirtyFlags.m_uFlags |= change.m_flags & 7;
	}
	g_lateChanges.clear();
	g_passThread = 0;
}

// the three hooks as one allocator (the physics library, the Wwise manager and the ramp arrays use it)
SlAllocator::HeapAllocator g_SeSceneGraphCacheHeapAllocator = { SeSceneGraphCache_v2::AllocLow, SeSceneGraphCache_v2::AllocHigh,
															  SeSceneGraphCache_v2::Free };  // 0x00AF005C

void* SeSceneGraphCache_v2::AllocLow(unsigned int size, unsigned int alignment)
{
	return SlGlobalMalloc(size, alignment, 0, 0);
}

void* SeSceneGraphCache_v2::AllocHigh(unsigned int size, unsigned int alignment)
{
	return SlGlobalMalloc(size, alignment, 0, 1);
}

void SeSceneGraphCache_v2::Free(void* memory)
{
	SlGlobalFree(memory, 0);
}

// everything starts dirty
SeSceneGraphCache_v2::DirtyFlags::DirtyFlags()
	: m_tUpdate(&AllocHigh, &AllocLow, &Free, 256), m_tWorldTransform(&AllocHigh, &AllocLow, &Free, 256),
	m_tRender(&AllocHigh, &AllocLow, &Free, 256), m_tGraph(&AllocHigh, &AllocLow, &Free, 256)
{
	m_uFlags = (m_uFlags & ~8u) | 7u;
}

SeSceneGraphCache_v2::DirtyFlags::~DirtyFlags()
{
}

// a cache line is added (line 0, the scene list, when the application starts): it starts dirty
void SeSceneGraphCache_v2::DirtyFlags::Initialise()
{
	m_tUpdate.PushBackSet();
	m_tWorldTransform.PushBackSet();
	m_tRender.PushBackSet();
	m_tGraph.PushBackSet();
}
