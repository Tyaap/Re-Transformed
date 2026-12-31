#include "SlMemory/Common/SlMemory.h"
#include "SlAnimAllocator.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlDebug.h"

// Reserves the per-frame temporary animation heap: `size` bytes aligned to 16 from the game's
// allocator function pointer; the cursor starts at the base and the end is base + size.
// g_pAnimAllocate is a descriptive guess.

namespace
{
	const unsigned int kAlignment = 16;
}

char* SlAnimAllocator::m_pTempAllocStart;  // 0x00BC43BC
char* SlAnimAllocator::m_pTempAllocPtr;  // 0x00BC43C0
char* SlAnimAllocator::m_pTempAllocEnd;  // 0x00BC43C4
SlMutex g_AnimTempLock;  // 0x00BC43C8 (a critical section)

// the CPU hooks start out on the C runtime heap through this file's own wrappers, so the table is static data
static void* InternalAlloc(unsigned int size, unsigned int)
{
	return malloc(size);
}

static void InternalFree(void* memory)
{
	free(memory);
}

SlAllocator::HeapAllocator SlAnimAllocator::ms_tCpuAllocator = { InternalAlloc, InternalAlloc, InternalFree };  // 0x00B0AF20

// the temporary heap emptied (each frame's sync)
void SlAnimAllocator::TempAllocReset()
{
	m_pTempAllocPtr = m_pTempAllocStart;
}

void SlAnimAllocator::TempAllocInit(unsigned int size)
{
	m_pTempAllocStart = static_cast<char*>(ms_tCpuAllocator.m_pAllocLow(size, kAlignment));
	m_pTempAllocEnd = m_pTempAllocStart + size;
	m_pTempAllocPtr = m_pTempAllocStart;
}

void SlAnimAllocator::TempAllocShutdown()
{
	if (m_pTempAllocStart != 0)
	{
		ms_tCpuAllocator.m_pFree(m_pTempAllocStart);
	}
	m_pTempAllocStart = 0;
	m_pTempAllocEnd = 0;
	m_pTempAllocPtr = 0;
}

// the next aligned block of the temporary heap, under its lock; null when it is full
void* SlAnimAllocator::TempAlloc(unsigned int size, unsigned int alignment)
{
	g_AnimTempLock.Lock();
	char* const block = reinterpret_cast<char*>((reinterpret_cast<size_t>(m_pTempAllocPtr) + alignment - 1) & ~static_cast<size_t>(alignment - 1));
	m_pTempAllocPtr = block + size;
	if (m_pTempAllocPtr <= m_pTempAllocEnd)
	{
		g_AnimTempLock.Unlock();
		return block;
	}
	m_pTempAllocPtr = block;
	SlDebugPrintfNoLevel("SlAnimAllocator::TempAlloc - Out of space\n");
	g_AnimTempLock.Unlock();
	return 0;
}
