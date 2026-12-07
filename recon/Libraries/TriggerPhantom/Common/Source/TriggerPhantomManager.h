#pragma once
#include "SeParticle/Common/SeParticleCloner.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class TriggerPhantomManager : public SeManagerBase
{
public:
    virtual ~TriggerPhantomManager(); // 0x0044CF50
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044D230
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x0044D250
    virtual int OnReset() override; // 0x0044D280
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044DBE0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044DBE0
    virtual SeManagerBase * GetManager() const override; // 0x0044DBC0
    virtual int GetManagerListVisible() override; // 0x0044DBB0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044DBA0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044DB90
    virtual int OnOpen() override; // 0x005768C0
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x0075B850

    static TriggerPhantomManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3D8
    static SE_RTTI m_SE_RTTI;  // 0x00EB29F8

    TriggerPhantomManager();  // 0x0044CE90 [scored]
    void ClearParticleClones();  // 0x0044D110
    void OnPostIntegrate(float);  // 0x0044D120
    void TriggerToLap(int);  // 0x0044D2A0
    void TriggerOnLoads();  // 0x0044D4D0

    SeParticleCloner * m_pParticleCloner; // +0xD0
    unsigned int m_enabled; // +0xD4
    int m_requested; // +0xD8
    int m_forcedLap; // +0xDC
};

extern int g_bShowTriggerPhantoms;                                          // 0x00E9A918 (TriggerPhantomManager.cpp)
