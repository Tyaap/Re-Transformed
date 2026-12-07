#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeLocatorManager : public SeManagerBase
{
public:
    virtual ~SeLocatorManager() {} // 0x005659F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00565810
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005658C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005658C0
    virtual SeManagerBase *GetManager() const; // 0x005658D0
    virtual int GetManagerListVisible(); // 0x005658F0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00565900
    virtual void SetMetaFileSerialise(unsigned int); // 0x00565910
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EAE518
    static SeLocatorManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A378

    SeLocatorManager();  // 0x00565830
};
