// The scene allocator's hooks: the alloc and free functions are this file's wrappers over the C runtime heap, so the
// table is static data.
#include "SlSceneAllocator.h"

static void* InternalAlloc(unsigned int size, unsigned int)
{
	return malloc(size);
}

static void InternalFree(void* memory)  // 0x0062A2C0
{
	free(memory);
}

SlAllocator::HeapAllocator g_SlSceneAllocator = { InternalAlloc, InternalAlloc, InternalFree };  // 0x00B192DC
