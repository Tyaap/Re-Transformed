// The scene graph cache's memory hooks (the high and low ends of the global heap) and its dirty
// flags (see Libraries/Race/Source/RacingGame/SeSceneGraphCache.h). The same three functions serve other arrays
// whose storage comes and goes with levels (the ramp nodes' serialised arrays, the physics
// library's allocator, the Wwise manager's free hooks).
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include <new>
#include <stdlib.h>
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"

// the cache lines (initialised before the dirty flags)
SlTPodArray<SeSceneGraphCache_v2::CacheLine> SeSceneGraphCache_v2::ms_tCacheLines(&SeSceneGraphCache_v2::AllocHigh, &SeSceneGraphCache_v2::AllocLow, &SeSceneGraphCache_v2::Free, 0x20);  // 0x00AF0068
SeSceneGraphCache_v2::DirtyFlags SeSceneGraphCache_v2::ms_tDirtyFlags;  // 0x00BC3E58

// the three hooks as one allocator (the physics library, the Wwise manager and the ramp arrays use it)
SlAllocator::HeapAllocator g_SeSceneGraphCacheHeapAllocator = { SeSceneGraphCache_v2::AllocLow, SeSceneGraphCache_v2::AllocHigh,
															  SeSceneGraphCache_v2::Free };   // 0x00AF005C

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
	: m_tUpdate(&AllocHigh, &AllocLow, &Free, 0x100), m_tWorldTransform(&AllocHigh, &AllocLow, &Free, 0x100),
	m_tRender(&AllocHigh, &AllocLow, &Free, 0x100), m_tGraph(&AllocHigh, &AllocLow, &Free, 0x100)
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
