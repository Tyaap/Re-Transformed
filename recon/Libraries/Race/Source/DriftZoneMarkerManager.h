#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class DriftZoneMarkerManager : public SeManagerBase
{
public:
    virtual ~DriftZoneMarkerManager(); // 0x0066F580
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0066F530
    virtual void OnDelete() override; // 0x0050CA90
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x0044A790
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0066F4F0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0066F4F0
    virtual SeManagerBase * GetManager() const override; // 0x0066F560
    virtual int GetManagerListVisible() override; // 0x0066F500
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0066F510
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0066F520
    virtual int OnOpen() override; // 0x0067F970
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EBE368
    static DriftZoneMarkerManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3E0

    DriftZoneMarkerManager();  // 0x0066F490 [fp-callees]
};
