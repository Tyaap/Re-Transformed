#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeAnimatorLocatorManager : public SeManagerBase
{
public:
    virtual ~SeAnimatorLocatorManager() {} // 0x004F04C0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F0080
    virtual SE_RTTI *GetSE_RTTI() const; // 0x004F0380
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x004F0380
    virtual SeManagerBase *GetManager() const; // 0x004F0390
    virtual int GetManagerListVisible(); // 0x004F03B0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004F03C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004F03D0
    virtual int OnOpen() override; // 0x005768C0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00E9F408
    static SeAnimatorLocatorManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3D4

    SeAnimatorLocatorManager();  // 0x004F0190
};
