// The resource database's allocators. The CPU hooks start out on the C runtime heap through this file's own wrappers,
// so the table is static data.
#include "SlResourceAllocator.h"

static void* InternalAlloc(unsigned int size, unsigned int)
{
	return malloc(size);
}

static void InternalFree(void* memory)
{
	free(memory);
}

SlAllocator::HeapAllocator SlResourceAllocator::ms_tCpuAllocator = { InternalAlloc, InternalAlloc, InternalFree };  // 0x00B192B8
SlAllocator::HeapAllocator SlResourceAllocator::ms_tGpuAllocator;  // 0x00BC6918
