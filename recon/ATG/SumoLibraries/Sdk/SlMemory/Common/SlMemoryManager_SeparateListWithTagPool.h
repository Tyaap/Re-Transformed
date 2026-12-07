#pragma once
#include "SlMemoryPoolBlock.h"

class SlMemoryManager_SeparateListWithTagPool
{
public:
    bool FullSanityCheck() const;  // 0x0041ECB0
    static bool CheckIntegrity(const SlMemoryManager_SeparateListWithTagPool*);  // 0x0041ECC0

    char m_unknown0[0x10];
    unsigned int m_usedBytes; // +0x10
    unsigned int m_freeBytes; // +0x14
    unsigned int m_usedBlocks; // +0x18
    unsigned int m_freeBlocks; // +0x1C
    char m_unknown20[0x10];
    SlMemoryPoolBlock m_blocks; // +0x30
    char m_unknown50[0x14];
    unsigned int m_base; // +0x64
    unsigned int m_size; // +0x68
    char m_unknown6C[0x14]; // up to the class size 0x80
};
