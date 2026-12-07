#pragma once
// The resource database's allocators (SlResourceAllocator.cpp): the CPU one starts out on the C runtime heap, the
// GPU one is zero until the engine sets it.
#include "SlFile/Common/SlHeapAllocator.h"

class SlResourceAllocator
{
public:
	static SlAllocator::HeapAllocator ms_tCpuAllocator;     // 0x00B192B8
	static SlAllocator::HeapAllocator ms_tGpuAllocator;     // 0x00BC6918
};
