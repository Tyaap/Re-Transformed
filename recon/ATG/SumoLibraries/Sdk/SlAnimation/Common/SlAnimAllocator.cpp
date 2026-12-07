#include "SlMemory/Common/SlMemory.h"
#include "SlAnimation/Common/SlAnimAllocator.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlDebug.h"

// Reserves the per-frame temporary animation heap: `size` bytes aligned to 16 from the game's
// allocator function pointer; the cursor starts at the base and the end is base + size.
// g_AnimTempBase / g_AnimTempCursor / g_AnimTempEnd and
// g_pAnimAllocate are descriptive guesses.

// the CPU hooks start out on the C runtime heap through this file's own wrappers (Wii U names; on PC the
// identical copies of the allocator files fold into one, 0x004959F0 and 0x0062A2C0), so the table is static data
static void* InternalAlloc(unsigned int size, unsigned int)
{
	return malloc(size);
}

static void InternalFree(void* memory)
{
	free(memory);
}

SlAllocator::HeapAllocator SlAnimAllocator::ms_tCpuAllocator = { InternalAlloc, InternalAlloc, InternalFree };   // 0x00B0AF20
char* g_AnimTempBase;                                                       // 0x00BC43BC
char* g_AnimTempCursor;                                                     // 0x00BC43C0
char* g_AnimTempEnd;                                                        // 0x00BC43C4

namespace
{
	const unsigned int kAlignment = 0x10;
}

// the temporary heap emptied (each frame's sync)
void SlAnimAllocator::TempAllocReset()
{
	g_AnimTempCursor = g_AnimTempBase;
}

void SlAnimAllocator::TempAllocInit(unsigned int size)
{
	g_AnimTempBase = static_cast<char*>(ms_tCpuAllocator.m_pAllocLow(size, kAlignment));
	g_AnimTempEnd = g_AnimTempBase + size;
	g_AnimTempCursor = g_AnimTempBase;
}

void SlAnimAllocator::TempAllocShutdown()
{
	if (g_AnimTempBase != 0)
	{
		ms_tCpuAllocator.m_pFree(g_AnimTempBase);
	}
	g_AnimTempBase = 0;
	g_AnimTempEnd = 0;
	g_AnimTempCursor = 0;
}

struct _RTL_CRITICAL_SECTION;

SlMutex g_AnimTempLock;                                               // 0x00BC43C8 (a critical section)

// the next aligned block of the temporary heap, under its lock; null when it is full
void* SlAnimAllocator::TempAlloc(unsigned int size, unsigned int alignment)
{
	g_AnimTempLock.Lock();
	char* const block = reinterpret_cast<char*>((reinterpret_cast<unsigned int>(g_AnimTempCursor) + alignment - 1) & ~(alignment - 1));
	g_AnimTempCursor = block + size;
	if (g_AnimTempCursor <= g_AnimTempEnd)
	{
		g_AnimTempLock.Unlock();
		return block;
	}
	g_AnimTempCursor = block;
	SlDebugPrintfNoLevel("SlAnimAllocator::TempAlloc - Out of space\n");
	g_AnimTempLock.Unlock();
	return 0;
}
