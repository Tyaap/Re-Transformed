#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class RaceNodeManager : public SeManagerBase
{
public:
    virtual ~RaceNodeManager(); // 0x0066D170
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0066D130
    virtual void OnDelete() override; // 0x0050CA90
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x0044A790
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0066D0F0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0066D0F0
    virtual SeManagerBase * GetManager() const override; // 0x0066D150
    virtual int GetManagerListVisible() override; // 0x0066D100
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0066D110
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0066D120
    virtual int OnOpen() override; // 0x0052CCC0
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x0075B850

    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A43C
    static SE_RTTI m_SE_RTTI;  // 0x00E9FFE8

    RaceNodeManager();  // 0x0066D090 [fp-callees]
};
