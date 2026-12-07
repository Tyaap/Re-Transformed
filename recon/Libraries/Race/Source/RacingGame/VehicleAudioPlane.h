#pragma once
#include "eVehicleTypes.h"
#include "CollisionThresholds.h"
#include "Libraries/Race/Source/VehicleAudio.h"

class Racer;

class VehicleAudioPlane : public ::VehicleAudioBase
{
public:
    virtual ~VehicleAudioPlane(); // 0x0087EF10
    virtual void UpdateEngine(float) override; // 0x0087EF50
    virtual void UpdateSurfaceContact(float) override; // 0x0087F270
    virtual float GetCollisionThreshold(CollisionThresholds) override; // 0x0087EED0
    virtual void UpdateSuspension(float) override; // 0x0068CB30
    virtual void ResetVars() override; // 0x0087EEC0

    VehicleAudioPlane(Racer*, ::eVehicleTypes);  // 0x0087EEA0 [vtable-ref]

    int m_bDrifting; // +0x248
};

class VehicleAudioPlane_Tweaks
{
public:
    VehicleAudioPlane_Tweaks();  // 0x0087EE50

    float m_valueMulti; // +0x0
    float m_maxPlaneLinearVel; // +0x4
    float m_maxAngularVel; // +0x8
    float m_maxAngularVelRange; // +0xC
    float m_maxPitchRollMul; // +0x10
    float m_softCollision; // +0x14
    float m_mediumCollision; // +0x18
};
