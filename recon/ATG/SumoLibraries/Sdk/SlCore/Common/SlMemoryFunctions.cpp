#include "SlCore/Common/SlMemoryFunctions.h"
#include "SlMemory/Common/SlMemory.h"
#include <stdlib.h>

void MemFree(void* memory)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 0);
}

void* MemAllocAligned(unsigned int size, unsigned int alignment)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, alignment, 0, 0);
}

void* MemAlloc(unsigned int size)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, 4, 0, 0);
}

// The libraries' default allocation hooks (the animation, scene and SumoTool hook pairs at
// 0x00B0AF20, 0x00B192B8 / 0x00B192DC and 0x00BBF92C start out pointing here): the C runtime heap,
// the alignment ignored.
void* SlDefaultAllocate(unsigned int size, unsigned int)
{
	return malloc(size);
}

void SlDefaultFree(void* memory)
{
	free(memory);
}

// The SumoTool hooks (SlMemory.h) start at the defaults; their callers pass more arguments than the
// defaults read.
void* (*SumoToolGlobalMalloc)(unsigned int size, int alignment, int array, int reserved) =
reinterpret_cast<void* (*)(unsigned int, int, int, int)>(&SlDefaultAllocate);   // 0x00BBF92C
void (*SumoToolGlobalFree)(void* memory, int array) =
reinterpret_cast<void (*)(void*, int)>(&SlDefaultFree);                         // 0x00BBF930
