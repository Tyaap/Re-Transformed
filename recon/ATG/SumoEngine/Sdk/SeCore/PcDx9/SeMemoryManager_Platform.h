#pragma once
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlHeapListSmbCombined.h"

class SeMemoryManager;

class SeMemoryManager_Platform
{
public:
    ~SeMemoryManager_Platform();  // 0x0075B850 (folded empty body)
    static void CreateDebugMemory();  // 0x0075B850 (folded empty body)
    static SlHeap_SeperateList *ms_ptGpuMemory;  // 0x00BC3EFC
    static bool ValidateSystemHeap();  // 0x00510470
    static void CreateCpuMemory();  // 0x005106A0

    SeMemoryManager * m_pOwner; // +0x0
};
