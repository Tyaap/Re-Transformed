#pragma once
#include "Libraries/Race/Source/iSCarClasses/iSEngAuSim.h"
#include "eVehicleTypes.h"
#include "CollisionThresholds.h"
#include "Libraries/Race/Source/VehicleAudio.h"

class Racer;

class VehicleAudioBoat : public ::VehicleAudioBase
{
public:
    virtual ~VehicleAudioBoat(); // 0x0087FBD0
    virtual void UpdateEngine(float) override; // 0x0087EB40
    virtual void UpdateSurfaceContact(float) override; // 0x0087E3E0
    virtual float GetCollisionThreshold(CollisionThresholds) override; // 0x0087E330
    virtual void UpdateSuspension(float) override; // 0x0068CB30
    virtual void ResetVars() override; // 0x0087E2D0

    float GetSpeedRatio();  // 0x0087E370
    VehicleAudioBoat(Racer*, ::eVehicleTypes);  // 0x0087E9A0 [vtable-ref]

    ::iSEngAuSim m_engineSim; // +0x248
    float m_splashTime; // +0x330
    int m_splashing; // +0x334
    float m_splashLevel; // +0x338
    int m_splashCount; // +0x33C
    int m_drifting; // +0x340
    int m_splashStates[5]; // +0x344
    int m_underwater; // +0x358
    int m_firstUpdate; // +0x35C
    float m_wakeLevel; // +0x360
    int m_wakeState; // +0x364
};

class VehicleAudioBoat_Tweaks
{
public:
    VehicleAudioBoat_Tweaks();  // 0x0087E260

    float m_accountForSlip; // +0x0
    float m_valueMulti; // +0x4
    float m_topSpeed; // +0x8
    float m_cellDepthThreshold; // +0xC
    int m_count; // +0x10
    float m_bigSplashThreshold; // +0x14
    float m_mediumSplashThreshold; // +0x18
    float m_smallSplashThreshold; // +0x1C
    float m_maxAverageLoad; // +0x20
    float m_atRestRevs; // +0x24
    float m_softCollision; // +0x28
    float m_hardCollision; // +0x2C
};
