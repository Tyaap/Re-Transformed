#pragma once
// The utility library's allocator (SlUtilsAllocator::ms_tCpuAllocator): a heap allocator the engine hands it
// when the utilities manager opens. The ramps allocate their key arrays and lookup tables from it.
#include "SlFile/Common/SlHeapAllocator.h"

class SlUtilsAllocator
{
public:
	static SlAllocator::HeapAllocator ms_tCpuAllocator;  // 0x00BC6AF0
};
