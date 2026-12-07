#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeSkyManager : public SeManagerBase
{
public:
    virtual ~SeSkyManager() {} // 0x005376E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00538250
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00537620
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00537620
    virtual SeManagerBase *GetManager() const; // 0x00537630
    virtual int GetManagerListVisible(); // 0x00537650
    virtual unsigned int GetMetaFileSerialise() const; // 0x00537660
    virtual void SetMetaFileSerialise(unsigned int); // 0x00537670
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EAFA78
    static SeSkyManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A398

    SeSkyManager();  // 0x005375D0
};
