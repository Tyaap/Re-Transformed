#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class NavPathManager : public SeManagerBase
{
public:
    virtual ~NavPathManager(); // 0x0044A730
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044A770
    virtual void OnDelete() override; // 0x0050CA90
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x0044A790
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044A6D0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044A6D0
    virtual SeManagerBase * GetManager() const override; // 0x0044A6E0
    virtual int GetManagerListVisible() override; // 0x0044A700
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044A710
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044A720
    virtual int OnOpen() override; // 0x0067F970
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x0075B850

    NavPathManager() { SetUidName("NavPathManager", 1); }  // Calls SetUidName with "NavPathManager".
    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A428
    static SE_RTTI m_SE_RTTI;  // 0x00EA2BD0
};
