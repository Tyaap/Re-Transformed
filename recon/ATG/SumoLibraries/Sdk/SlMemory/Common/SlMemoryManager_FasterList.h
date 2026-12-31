#pragma once
#include "SlMemoryChunk.h"
#include "SlMemoryManagerBase.h"

class SlMemoryManager_FasterList : public SlMemoryManagerBase
{
public:
	SlMemoryManager_FasterList() {}
	SlMemoryManager_FasterList(const char *heapName, bool debugFill)
	{
		m_pszHeapName = heapName;
		m_pszName = "Main";
		m_pMemory = 0;
		m_pBlockData = 0;
		m_uUsedBytes = 0;
		m_uFreeBytes = 0;
		m_uUsedBlocks = 0;
		m_uFreeBlocks = 0;
		m_uAlignment = 32;
		m_uMemorySize = 0;
		m_allocCount = 0;
		m_bDebugFill = debugFill;
		m_sentinel.m_uGuardBegin = 0x7B474154;
		m_sentinel.m_pNext = &m_sentinel;
		m_sentinel.m_pPrevious = &m_sentinel;
		m_sentinel.m_pNextFree = &m_sentinel;
		m_sentinel.m_pPreviousFree = &m_sentinel;
		m_sentinel.m_uState = 0;
		m_sentinel.m_uSize = 0;
		m_sentinel.m_uGuardEnd = 0x5441477D;
		m_pFirstChunk = 0;
		m_iChunkSize = 0;
	}
	void Bind(void* memory, unsigned int size);  // 0x0041E260
	void* AllocLow(unsigned int size);  // 0x0041E310
	void* AlignLow(unsigned int size, unsigned int alignment);  // 0x0041E410
	void* AllocHigh(unsigned int size);  // 0x0041E610
	void* AlignHigh(unsigned int size, unsigned int alignment);  // 0x0041E710
	void Free(void* memory);  // 0x0041E910
	bool FullSanityCheck() const;  // 0x0041EA60
	static bool CheckIntegrity(const SlMemoryManager_FasterList* manager);  // 0x0041EA70

	SlMemoryChunk m_sentinel; // +0x30
	SlMemoryChunk* m_pFirstChunk; // +0x50
	int m_iChunkSize; // +0x54
};
