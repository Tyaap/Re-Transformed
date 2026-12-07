#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeProjectManager : public SeManagerBase
{
public:
    virtual ~SeProjectManager() {} // 0x00579260
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0057A910
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00579200
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00579200
    virtual SeManagerBase *GetManager() const; // 0x00579210
    virtual int GetManagerListVisible(); // 0x00579230
    virtual unsigned int GetMetaFileSerialise() const; // 0x00579240
    virtual void SetMetaFileSerialise(unsigned int); // 0x00579250
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EBB648
    static SeProjectManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A420

    SeProjectManager();  // 0x005791E0
};
