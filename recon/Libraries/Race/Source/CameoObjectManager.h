#pragma once
#include "SeCore/Common/SeManagerBase.h"

class CameoObjectInstanceNode;
class Racer;
class SE_RTTI;
class SeAttribute;
class SeMenu;

class CameoObjectManager : public SeManagerBase
{
public:
    virtual ~CameoObjectManager(); // 0x00699CF0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00699C10
    virtual void OnDelete() override; // 0x0050CA90
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x0044A790
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00699BD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00699BD0
    virtual SeManagerBase * GetManager() const override; // 0x00699CD0
    virtual int GetManagerListVisible() override; // 0x00699BE0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00699BF0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00699C00
    virtual int OnOpen() override; // 0x0067F970
    virtual int OnDump() override; // 0x0066F550
    virtual void Close(); // 0x00699C30

    static CameoObjectManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3EC
    static SE_RTTI m_SE_RTTI;  // 0x00EB0198

    CameoObjectManager();  // 0x00699B60 [fp-callees]
    void MoveFlagManToLine(float);  // 0x00699C40 [file-fp]
    void WaveFlagMan();  // 0x00699C70
    void OnRacerFinalLap(Racer*);  // 0x00699C90
    void OnRacerFinished();  // 0x00699CB0
    CameoObjectInstanceNode * FindFlagMan();  // 0x00699D30
    void SetUpFlagMan();  // 0x00699F40

    unsigned int m_enabled; // +0xD0
    CameoObjectInstanceNode * m_pFlagMan; // +0xD4
};
