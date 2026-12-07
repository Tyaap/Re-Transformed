#pragma once
#include "SlPhysics/Common/Shared/CarDamageWheel.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"

class CarDamage
{
public:
    virtual ~CarDamage();
    SlBody* GetFreeWheelBody();
    void SetDetachWheel(eCarWheel wheel, unsigned int detach, SlSimdMath::SlMatrix4* transform);
    void SetBreakWheelAxle(eCarWheel wheel, unsigned int breakAxle, float camber, float toe);
    void SetApplyDamageDamping(unsigned int apply, float linearDamping, float angularDamping);
    void Reset();
    void UpdateSAPVisibility(unsigned int visible) { SlPhysicsManager* const manager = m_pCar->m_pManager; if (manager == 0) { return; } if (visible != 0) { manager->AddDynamicBody(m_pBody); } else { manager->RemoveBody(m_pBody); } }  // no PC copy
    CarDamage(CarPhysics&);  // 0x004D80D0
    // ~CarDamage();  // 0x004D8210
    // ~CarDamage();  // 0x004D8280
    // Reset();  // 0x004D82C0

    CarPhysics * m_pCar; // +0x4
    float m_savedLinearDamping; // +0x8
    float m_savedAngularDamping; // +0xC
    unsigned int m_restoreDamping; // +0x10
    CarDamageWheel m_wheels[4]; // +0x14
    SlBody * m_pWheelBodies[4]; // +0x44
    SlBody * m_pBody; // +0x54
};
