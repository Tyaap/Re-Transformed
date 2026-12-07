#pragma once
#include "Libraries/Race/Source/iSCarClasses/iSEngAuSim.h"
#include "eVehicleTypes.h"
#include "CollisionThresholds.h"
#include "Libraries/Race/Source/VehicleAudio.h"

class Racer;

class VehicleAudioCar : public ::VehicleAudioBase
{
public:
    virtual ~VehicleAudioCar(); // 0x0087FBD0
    virtual void UpdateEngine(float) override; // 0x0087FC60
    virtual void UpdateSurfaceContact(float) override; // 0x0087F4D0
    virtual float GetCollisionThreshold(CollisionThresholds) override; // 0x0087F3A0
    virtual void UpdateCollisions(float) override; // 0x0087F350
    virtual void UpdateSuspension(float) override; // 0x0068CB30
    virtual void ResetVars() override; // 0x0087F360

    void UpdateCarEngineParams(float, float, float, float, float, float, float, float);  // 0x0087F3E0
    VehicleAudioCar(Racer*, ::eVehicleTypes);  // 0x0087FA60 [vtable-ref]

    ::iSEngAuSim m_engineSim; // +0x248
    unsigned int m_driftWobbleStep; // +0x330
    int m_surface; // +0x334
    int m_lastSurface; // +0x338
    float m_surfaceBlendFrom; // +0x33C
    float m_surfaceBlendTime; // +0x340
    float m_surfaceBlendDuration; // +0x344
    int m_wasInContact; // +0x348
    int m_inContact; // +0x34C
    float m_contactBlendFrom; // +0x350
    float m_contactBlendTime; // +0x354
    float m_contactBlendDuration; // +0x358
    int m_paramsChanged; // +0x35C
};

class VehicleAudioCar_Tweaks
{
public:
    VehicleAudioCar_Tweaks();  // 0x0087F2E0

    float m_sideSkidThreshold; // +0x0
    float m_fwdSkidThreshold; // +0x4
    float m_valueMulti; // +0x8
    float m_driftVolMulti; // +0xC
    float m_skidVolMulti; // +0x10
    float m_audioBoostMaxShift; // +0x14
    float m_limiterWaveFreq; // +0x18
    float m_unknown1C; // +0x1C
    float m_limiterRpmMulti; // +0x20
    float m_driftInOutTime; // +0x24
    float m_fadeTimeMs; // +0x28
    float m_softCollision; // +0x2C
    float m_hardCollision; // +0x30
};
