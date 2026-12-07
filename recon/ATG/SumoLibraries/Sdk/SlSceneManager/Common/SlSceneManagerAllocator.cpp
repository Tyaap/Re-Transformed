// The scene library's allocators, when given: the scene's alloc/free hooks start out on the C runtime heap
// through this file's own wrappers (Wii U: InternalAlloc / InternalFree in SlSceneManagerAllocator; on PC the
// identical copies of the allocator files fold into one, 0x004959F0 and 0x0062A2C0), so the table is static data.
#include "SlSceneAllocator.h"

static void* InternalAlloc(unsigned int size, unsigned int)
{
	return malloc(size);
}

static void InternalFree(void* memory)   // 0x0062A2C0
{
	free(memory);
}

SlAllocator::HeapAllocator g_SlSceneAllocator = { InternalAlloc, InternalAlloc, InternalFree };   // 0x00B192DC
