#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlPhysicsManager;

class SePhysicsManager : public SeManagerBase
{
public:
    virtual ~SePhysicsManager() {} // 0x0052AB30
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0052AA40
    virtual int OnCreateObjects() override; // 0x0052AA50
    virtual void OnPreUpdate() override; // 0x0052AC00
    virtual SE_RTTI *GetSE_RTTI() const; // 0x0052AA60
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0052AA60
    virtual SeManagerBase *GetManager() const; // 0x0052AA70
    virtual int GetManagerListVisible(); // 0x0052AA90
    virtual unsigned int GetMetaFileSerialise() const; // 0x0052AAA0
    virtual void SetMetaFileSerialise(unsigned int); // 0x0052AAB0
    virtual int OnOpen() override; // 0x0052AD50
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0052ABC0

    static SePhysicsManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3CC
    static SE_RTTI m_SE_RTTI;  // 0x00E9AA58

    SePhysicsManager();  // 0x0052AAC0
    int ResetWorld();  // 0x0052AC30

    SlPhysicsManager * m_pPhysicsManager; // +0xD0
    SlCollisionRay m_ray; // +0xE0
};
