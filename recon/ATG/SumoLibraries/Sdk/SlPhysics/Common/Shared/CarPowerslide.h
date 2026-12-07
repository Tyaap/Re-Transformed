#pragma once
#include "math.h"
#include "CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"

class CarPowerslide
{
public:
    CarPowerslide(CarPhysics &car) : m_pCar(&car), m_useTrackUp(0), m_slideAmount(0.0f), m_steeringIntoSlide(0), m_severity(0.0f), m_forcedSteer(0.0f), m_forcedTime(0.0f), m_forcedHold(0.0f), m_forcedSlideStarted(0), m_rearSideSpeed(0.0f), m_previousRearSideSpeed(0.0f), m_yawRate(0.0f), m_yawAcceleration(0.0f), m_maintainedSpeed(0.0f), m_timeSinceCollision(0.0f), m_slideStartTimer(0.0f) {}
    const CarPowerSlideConfig *GetConfig() const;
    int GetCanPowerslide();
    void UpdateSeverity() { m_severity = static_cast<float>(fabsf(m_pCar->m_slipAngle) * 0.033333335f); }  // no PC copy
    void UpdateVelocity(float dt) { if (m_pConfig->m_mBAllowPowerSlide != 0) { if (m_slideAmount > 0.0f) { const float speedChange = m_pCar->m_velocityChangeLength; UpdateYaw(dt); UpdateDampSideVelocity(dt); UpdateMaintainSpeed(speedChange); } UpdateSeverity(); } }  // no PC copy
    void CalcForces(float);  // 0x004D69A0
    void UpdateYaw(float);  // 0x004D6AC0
    void UpdateMaintainSpeed(float);  // 0x004D6F70
    void UpdateDampSideVelocity(float);  // 0x004D71F0
    // GetCanPowerslide();  // 0x004D7360

    CarPhysics * m_pCar; // +0x0
    CarPowerSlideConfig * m_pConfig; // +0x4
    CarPowerSlideConfig * m_pForcedConfig; // +0x8
    CarPowerSlideConfig * m_pOverrideConfig; // +0xC
    int m_useTrackUp; // +0x10
    float m_slideAmount; // +0x14
    unsigned int m_steeringIntoSlide; // +0x18
    float m_severity; // +0x1C
    float m_forcedSteer; // +0x20
    float m_forcedTime; // +0x24
    float m_forcedHold; // +0x28
    char m_unknown2C[0x4];
    int m_forcedSlideStarted; // +0x30
    float m_rearSideSpeed; // +0x34
    float m_previousRearSideSpeed; // +0x38
    float m_yawRate; // +0x3C
    float m_yawAcceleration; // +0x40
    float m_maintainedSpeed; // +0x44
    float m_timeSinceCollision; // +0x48
    float m_slideStartTimer; // +0x4C
    char m_unknown50[0x10]; // up to the class size 0x60
};
