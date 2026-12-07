#pragma once
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SePostFxManager : public SeManagerBase
{
public:
    virtual ~SePostFxManager() {} // 0x00536230
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00536EA0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005361B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005361B0
    virtual SeManagerBase *GetManager() const; // 0x005361C0
    virtual int GetManagerListVisible(); // 0x005361E0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005361F0
    virtual void SetMetaFileSerialise(unsigned int); // 0x00536200
    virtual int OnOpen() { return 1; } // 0x0052CCC0
    virtual void OnPostManagersInitialised() override; // 0x00536270
    virtual void OnDeleteObjects() {} // 0x0075B850
    virtual void OnClose() {} // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EAFF38
    static SePostFxManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A42C

    SePostFxManager();  // 0x00536210
};
