#pragma once
#include "SlMemoryChunk.h"
#include "SlMemoryManagerBase.h"

// Base class given by hand (docs/Overrides.csv).
class SlMemoryManager_FasterList : public SlMemoryManagerBase
{
public:
    SlMemoryManager_FasterList() {}
    SlMemoryManager_FasterList(const char *heapName, bool debugFill) { m_pszHeapName = heapName; m_pszName = "Main"; m_pMemory = 0; m_pBlockData = 0; m_uUsedBytes = 0; m_uFreeBytes = 0; m_uUsedBlocks = 0; m_uFreeBlocks = 0; m_uAlignment = 0x20; m_uMemorySize = 0; m_allocCount = 0; m_bDebugFill = debugFill; m_sentinel.m_uGuardBegin = 0x7B474154; m_sentinel.m_pNext = &m_sentinel; m_sentinel.m_pPrevious = &m_sentinel; m_sentinel.m_pNextFree = &m_sentinel; m_sentinel.m_pPreviousFree = &m_sentinel; m_sentinel.m_uState = 0; m_sentinel.m_uSize = 0; m_sentinel.m_uGuardEnd = 0x5441477D; m_pFirstChunk = 0; m_iChunkSize = 0; }
    void Bind(void*, unsigned int);  // 0x0041E260 [scored]
    void* AllocLow(unsigned int);  // 0x0041E310
    void* AlignLow(unsigned int, unsigned int);  // 0x0041E410
    void* AllocHigh(unsigned int);  // 0x0041E610
    void* AlignHigh(unsigned int, unsigned int);  // 0x0041E710
    void Free(void*);  // 0x0041E910
    bool FullSanityCheck() const;  // 0x0041EA60
    static bool CheckIntegrity(const SlMemoryManager_FasterList*);  // 0x0041EA70

    SlMemoryChunk m_sentinel; // +0x30
    SlMemoryChunk * m_pFirstChunk; // +0x50
    int m_iChunkSize; // +0x54
};
