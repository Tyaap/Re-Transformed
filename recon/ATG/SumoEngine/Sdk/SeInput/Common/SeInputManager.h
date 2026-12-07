#pragma once
#include "SeInputManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeInputManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual ~SeInputManager();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3BC
    static SE_RTTI m_SE_RTTI;  // 0x00EAB7F8
    void OnDeleteObjects();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62)
    void OnClose();  // 0x005157B0
    void OnPreUpdate();  // 0x005157C0
    // GetSE_RTTI() const;  // 0x005157D0
    // GetManager() const;  // 0x005157E0
    // GetManagerListVisible();  // 0x00515800
    // GetMetaFileSerialise() const;  // 0x00515810
    // SetMetaFileSerialise(unsigned int);  // 0x00515820
    SeInputManager();  // 0x00515830
    int OnOpen();  // 0x00515950
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00515CF0

    SeInputManager_Platform m_tPlatform; // +0xD0
};
