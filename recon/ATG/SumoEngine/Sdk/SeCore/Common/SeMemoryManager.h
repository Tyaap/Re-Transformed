#pragma once
#include "SeCore/PcDx9/SeMemoryManager_Platform.h"
#include "SlMemory/Common/SlDebugHeap.h"
#include "SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeMemoryManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeMemoryManager() {}  // scalar deleting destructor
    SE_RTTI *GetSE_RTTIPtr() const;
    static int ms_bCreated;  // 0x00BC3E40
    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A368
    static SE_RTTI m_SE_RTTI;  // 0x00EAA298
    static SlDebugHeap<SlMutex> *ms_ptDebugMemory;  // 0x00BC3E38
    static void Report();  // empty in the PC release build (calls reach the shared empty function 0x0075B850)
    int OnOpen();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59)
    void OnClose();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63)
    static void SetCpuMemoryPtr(SlCpuHeap*);  // 0x0050C7E0
    // GetSE_RTTI() const;  // 0x0050C7F0
    // GetManager() const;  // 0x0050C800
    // GetManagerListVisible();  // 0x0050C820
    // GetMetaFileSerialise() const;  // 0x0050C830
    // SetMetaFileSerialise(unsigned int);  // 0x0050C840
    SeMemoryManager();  // 0x0050C850
    // ~SeMemoryManager();  // 0x0050C8C0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0050C950
    static bool ValidateHeaps();  // 0x0050C960
    static void CreateMemoryManager();  // 0x0050C9F0
    static void * CpuAllocate(unsigned int, unsigned int, int, int);  // 0x00510820
    static void CpuFree(void*, int);  // 0x005108A0

    SeMemoryManager_Platform m_tPlatform; // +0xD0
};

extern SlCpuHeap* g_SeMemoryManager_cpuHeap;  // 0x00BC3E3C
