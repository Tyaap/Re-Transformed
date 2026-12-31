// Each thread has a stack of scratch areas (m_tops, the current one m_current) whose entries are
// the next free address. An allocation is aligned and bumps that address; freeing the most recent
// allocation (the same size and alignment) gives it back, anything else is left until the area is
// reset.
#include "SlThreadScratch.h"
#include "SlRenderAllocator.h"
#include "SlCore/PcDx9/SlThread_Platform.h"

// the address arrays follow the slots: every slot starts empty and ends where the next one begins
void TempAllocMemoryBlock::SetupPointerTable()
{
	m_starts = reinterpret_cast<char**>(m_memory + m_stride * m_count);
	m_tops = m_starts + m_count;
	m_ends = m_tops + m_count;
	for (unsigned int i = 0; i < m_count; ++i)
	{
		m_starts[i] = m_memory + m_stride * i;
		m_tops[i] = m_starts[i];
		m_ends[i] = m_starts[i] + m_stride;
	}
}

// each lane's start, top and end after the lanes' memory
const unsigned int kLanePointersSize = 3 * sizeof(char*);

// the slots are "size" apart in the arrays the thread uses, whatever the lanes' aligned stride
void SlGraphicsAllocator_Platform_TempAllocInit(unsigned int count, unsigned int size)
{
	const unsigned int stride = size + 0xF & ~0xFu;
	g_tlsThreadLocalStorage.m_lanes.m_stride = stride;
	g_tlsThreadLocalStorage.m_count = count;
	g_tlsThreadLocalStorage.m_current = 0;
	g_tlsThreadLocalStorage.m_lanes.m_count = count;
	g_tlsThreadLocalStorage.m_lanes.m_usableSize = stride * count;
	g_tlsThreadLocalStorage.m_lanes.m_allocatedSize = (stride + kLanePointersSize) * count;
	g_tlsThreadLocalStorage.m_lanes.m_memory = static_cast<char*>(g_SlRenderAllocator.Alloc((stride + kLanePointersSize) * count, 16));
	g_tlsThreadLocalStorage.m_lanes.SetupPointerTable();
	char* memory = g_tlsThreadLocalStorage.m_lanes.m_memory;
	char** starts = reinterpret_cast<char**>(memory + size * count);
	char** tops = starts + count;
	char** ends = tops + count;
	g_tlsThreadLocalStorage.m_starts = starts;
	g_tlsThreadLocalStorage.m_tops = tops;
	g_tlsThreadLocalStorage.m_ends = ends;
	for (unsigned int i = 0; i < count; ++i)
	{
		starts[i] = memory;
		tops[i] = memory;
		ends[i] = starts[i] + size;
		memory += size;
	}
}

void SlGraphicsAllocator_Platform_TempAllocRequestDoubleSize()
{
	if (g_tlsThreadLocalStorage.m_moveState == kScratchMove_Idle && g_tlsThreadLocalStorage.m_count == 2)
	{
		const unsigned int stride = g_tlsThreadLocalStorage.m_lanes.m_stride + 0xF & ~0xFu;
		const unsigned int count = g_tlsThreadLocalStorage.m_lanes.m_count;
		g_tlsThreadLocalStorage.m_moveLanes.m_stride = stride;
		g_tlsThreadLocalStorage.m_moveLanes.m_count = count;
		g_tlsThreadLocalStorage.m_moveLanes.m_usableSize = stride * count;
		g_tlsThreadLocalStorage.m_moveLanes.m_allocatedSize = (stride + kLanePointersSize) * count;
		g_tlsThreadLocalStorage.m_moveLanes.m_memory = static_cast<char*>(g_SlRenderAllocator.Alloc2((stride + kLanePointersSize) * count, 16));
		g_tlsThreadLocalStorage.m_moveLanes.SetupPointerTable();
		g_tlsThreadLocalStorage.m_moveState = kScratchMove_TakeSlot0;
	}
}

void SlGraphicsAllocator_Platform_TempAllocRestoreOriginal()
{
	if (g_tlsThreadLocalStorage.m_moveState == kScratchMove_Waiting && g_tlsThreadLocalStorage.m_count == 2)
	{
		g_tlsThreadLocalStorage.m_moveState = kScratchMove_Relayout;
	}
}

// the end of a frame: a move goes one stage on, and the next slot starts empty
void SlGraphicsAllocator_Platform_TempAllocSwitchBuffers()
{
	switch (g_tlsThreadLocalStorage.m_moveState)
	{
	case kScratchMove_TakeSlot0:
		if (g_tlsThreadLocalStorage.m_current == 1)
		{
			g_tlsThreadLocalStorage.m_starts[0] = g_tlsThreadLocalStorage.m_moveLanes.m_memory;
			g_tlsThreadLocalStorage.m_tops[0] = g_tlsThreadLocalStorage.m_moveLanes.m_memory;
			g_tlsThreadLocalStorage.m_ends[0] = g_tlsThreadLocalStorage.m_starts[0] + g_tlsThreadLocalStorage.m_moveLanes.m_usableSize;
			g_tlsThreadLocalStorage.m_moveState = kScratchMove_TakeSlot1;
		}
		break;
	case kScratchMove_TakeSlot1:
		if (g_tlsThreadLocalStorage.m_current == 0)
		{
			g_tlsThreadLocalStorage.m_starts[1] = g_tlsThreadLocalStorage.m_lanes.m_memory;
			g_tlsThreadLocalStorage.m_tops[1] = g_tlsThreadLocalStorage.m_lanes.m_memory;
			g_tlsThreadLocalStorage.m_ends[1] = g_tlsThreadLocalStorage.m_starts[1] + g_tlsThreadLocalStorage.m_lanes.m_usableSize;
			g_tlsThreadLocalStorage.m_moveState = kScratchMove_Waiting;
		}
		break;
	case kScratchMove_Relayout:
		if (g_tlsThreadLocalStorage.m_current == 0)
		{
			g_tlsThreadLocalStorage.m_lanes.SetupPointerTable();
			g_tlsThreadLocalStorage.m_moveState = kScratchMove_Release;
		}
		break;
	case kScratchMove_Release:
		if (g_tlsThreadLocalStorage.m_current == 1)
		{
			if (g_tlsThreadLocalStorage.m_moveLanes.m_memory != 0)
			{
				g_SlRenderAllocator.Free(g_tlsThreadLocalStorage.m_moveLanes.m_memory);
			}
			g_tlsThreadLocalStorage.m_moveLanes.m_memory = 0;
			g_tlsThreadLocalStorage.m_moveLanes.m_starts = 0;
			g_tlsThreadLocalStorage.m_moveState = kScratchMove_Idle;
		}
		break;
	}
	g_tlsThreadLocalStorage.m_current = (g_tlsThreadLocalStorage.m_current + 1) % g_tlsThreadLocalStorage.m_count;
	g_tlsThreadLocalStorage.m_tops[g_tlsThreadLocalStorage.m_current] = g_tlsThreadLocalStorage.m_starts[g_tlsThreadLocalStorage.m_current];
}

void* SlGraphicsAllocator_Platform_TempAlloc(unsigned int size, unsigned int alignment, unsigned int)
{
	char*& top = g_tlsThreadLocalStorage.m_tops[g_tlsThreadLocalStorage.m_current];
	const size_t start = (reinterpret_cast<size_t>(top) + alignment - 1) & ~static_cast<size_t>(alignment - 1);
	top = reinterpret_cast<char*>(((size + alignment - 1) & ~(alignment - 1)) + start);
	return reinterpret_cast<void*>(start);
}

void SlGraphicsAllocator_Platform_TempFree(void* memory, unsigned int size, unsigned int alignment)
{
	char*& top = g_tlsThreadLocalStorage.m_tops[g_tlsThreadLocalStorage.m_current];
	if (top - ((size + alignment - 1) & ~(alignment - 1)) == memory)
	{
		top = static_cast<char*>(memory);
	}
}
