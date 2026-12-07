#pragma once
// Hand-written. The utility library's allocator (SlUtilsAllocator::ms_tCpuAllocator, 0xC
// bytes): a heap allocator the engine hands it when the utilities manager opens (a copy of the
// scene graph cache's, SeUtilsManager::OnOpen). The ramps allocate their key arrays
// and lookup tables from it.
// Known: the name and size, the copy and the calls. Not verified against the running game.
#include "SlFile/Common/SlHeapAllocator.h"

class SlUtilsAllocator
{
public:
	static SlAllocator::HeapAllocator ms_tCpuAllocator;                  // 0x00BC6AF0
};
