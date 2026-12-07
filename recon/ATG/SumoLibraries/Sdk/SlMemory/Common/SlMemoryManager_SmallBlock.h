#pragma once
#include "SlMemoryManager_SmallBlockPool.h"
#include "SlMemoryManagerBase.h"

// Base class given by hand (docs/Overrides.csv).
class SlMemoryManager_SmallBlock : public SlMemoryManagerBase
{
public:
    void GetBlockDataSizeAndAlignment(const SlMemoryManager_SmallBlockSize*, int, unsigned int&, unsigned int&);  // 0x0041EF00
    void Bind(void*, unsigned int, const SlMemoryManager_SmallBlockSize*, int);  // 0x0041EF60
    void* Alloc(unsigned int, unsigned int);  // 0x0041F120
    bool Free(void*);  // 0x0041F1B0
    bool FullSanityCheck() const;  // 0x0041F240
    static bool CheckIntegrity(const SlMemoryManager_SmallBlock*);  // 0x0041F250

    SlMemoryManager_SmallBlockElement * m_pPools; // +0x30
    SlMemoryManager_SmallBlockElement * m_pPoolsEnd; // +0x34
};
