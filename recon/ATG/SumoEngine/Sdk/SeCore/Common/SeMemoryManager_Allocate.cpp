// The engine's allocation hooks (the global allocator table and SlGlobalMalloc / SlGlobalFree
// point here once SeMemoryManager::CreateMemoryManager has run): small requests come from the
// small block manager, the rest from the low or the high end of the free-list manager; frees of
// memory outside the CPU heap go to the allocator table's foreign free.
#include "SeMemoryManager.h"
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlHeapListSmbCombined.h"
#include "SlMemory/Common/SlMemory.h"

bool SlCpuHeap::IsOurs(void* memory)
{
	const unsigned int address = reinterpret_cast<unsigned int>(memory);
	m_tMutex.Lock();
	const unsigned int smallBlocks = reinterpret_cast<unsigned int>(m_tSmallBlock.m_pMemory);
	const unsigned int chunks = reinterpret_cast<unsigned int>(m_tList.m_pFirstChunk);
	if ((address < smallBlocks || smallBlocks + m_tSmallBlock.m_uMemorySize <= address) &&
		(address < chunks || chunks + m_tList.m_iChunkSize <= address))
	{
		m_tMutex.Unlock();
		return false;
	}
	m_tMutex.Unlock();
	return true;
}

void SlCpuHeap::Free(void* memory)
{
	m_tMutex.Lock();
	if (!m_tSmallBlock.Free(memory))
	{
		m_tList.Free(memory);
	}
	m_tMutex.Unlock();
	if (m_pDebugHeap != 0)
	{
		m_pDebugHeap->RemoveAllocation(memory);
	}
}

void* SeMemoryManager::CpuAllocate(unsigned int size, unsigned int alignment, int, int fromHigh)
{
	SlCpuHeap* const heap = g_SeMemoryManager_cpuHeap;
	heap->m_tMutex.Lock();
	void* memory = heap->m_tSmallBlock.Alloc(size, alignment);
	if (fromHigh == 0)
	{
		if (memory == 0)
		{
			memory = heap->m_tList.AlignLow(size, alignment);
		}
	}
	else if (memory == 0)
	{
		memory = heap->m_tList.AlignHigh(size, alignment);
	}
	heap->m_tMutex.Unlock();
	if (heap->m_pDebugHeap != 0)
	{
		heap->m_pDebugHeap->AddAllocation(memory, size, heap->m_bTrackHigh);
	}
	return memory;
}

void SeMemoryManager::CpuFree(void* memory, int flags)
{
	if (memory == 0)
	{
		return;
	}
	if (g_SeMemoryManager_cpuHeap->IsOurs(memory))
	{
		g_SeMemoryManager_cpuHeap->Free(memory);
		return;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->m_pfnForeignFree(memory, flags);
}
