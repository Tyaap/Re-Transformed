#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObjectCollision : public SlCollisionListener
{
public:
    virtual ~WeaponObjectCollision(); // 0x007F15D0
    virtual void OnAddPoint(SlCollisionPoint*) override; // 0x007F1160

    void DoPhantomCheck(unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4*);  // 0x007F1200
    void InitCollision(unsigned int);  // 0x007F1300
    void OnCreate();  // 0x007F1330
    void OnDelete();  // 0x007F1380
    // ~WeaponObjectCollision();  // 0x007F13B0
    WeaponObjectCollision();  // 0x007F1430

    int m_active; // +0x8
    WeaponObject * m_pWeapon; // +0xC
    unsigned int m_collisionFlags; // +0x10
    SlCollShapeSphere * m_pShape; // +0x14
    SlCollisionPhantom m_phantom; // +0x20
    int m_collides; // +0x180
};
