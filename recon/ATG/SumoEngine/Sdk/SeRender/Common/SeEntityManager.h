#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeEntityManager : public SeManagerBase
{
public:
    virtual ~SeEntityManager() {} // 0x00542200
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00544840
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005421A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005421A0
    virtual SeManagerBase *GetManager() const; // 0x005421B0
    virtual int GetManagerListVisible(); // 0x005421D0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005421E0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005421F0
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A390
    static SE_RTTI m_SE_RTTI;  // 0x00E9B178

    SeEntityManager();  // 0x00542180
};
