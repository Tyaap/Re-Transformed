#pragma once

class SlMemoryManagerBase
{
public:
    static unsigned int m_sAllocTime;  // 0x00E98EC8
    unsigned int FloorLog2(unsigned int) const;  // 0x0041E1F0

    const char * m_pszHeapName; // +0x0
    const char * m_pszName; // +0x4
    void * m_pMemory; // +0x8
    void * m_pBlockData; // +0xC
    unsigned int m_uUsedBytes; // +0x10
    unsigned int m_uFreeBytes; // +0x14
    unsigned int m_uUsedBlocks; // +0x18
    unsigned int m_uFreeBlocks; // +0x1C
    unsigned int m_uAlignment; // +0x20
    unsigned int m_uMemorySize; // +0x24
    unsigned int m_allocCount; // +0x28
    bool m_bDebugFill; // +0x2C
};
