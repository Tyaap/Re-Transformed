#pragma once
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

// Base class given by hand (docs/Overrides.csv).
class CarEngine : public CarDriveLineComponent
{
public:
    CarEngine() { m_pSetup = 0; m_frictionScale = 1.0f; m_torqueScale = 1.0f; m_boostTorqueScale = 1.0f; }
    virtual ~CarEngine();
    virtual void Reset();
    float GetMinTorque(float) const;
    float GetMaxTorque(float) const;
    void CalcCurrentTorques(float);
    float GetThrottleForTorque(float) const;
    void UpdateSetup() { const CarDrivelineSetup* const setup = m_pSetup; m_inertia = setup->m_mFEngineInertia; m_inverseInertia = setup->m_mFEngineInertia != 0.0f ? 1.0f / setup->m_mFEngineInertia : 1.0f; m_maxRotations = setup->m_torqueCurve.m_fXMax * 0.10471971f; m_minRotations = setup->m_torqueCurve.m_fXMin * 0.10471971f; CalculateIdleThrottle(); }  // no PC copy
    // ~CarEngine();  // 0x004A5AD0
    // Reset();  // 0x004A5B10
    void CalculateIdleThrottle();  // 0x004A5BC0
    // CalcCurrentTorques(float);  // 0x004A5C50
    // GetThrottleForTorque(float) const;  // 0x004A5D40

    CarDrivelineSetup * m_pSetup; // +0x20
    float m_minTorque; // +0x24
    float m_maxTorque; // +0x28
    float m_torque; // +0x2C
    float m_frictionScale; // +0x30
    int m_noTorqueScale; // +0x34
    float m_idleThrottle; // +0x38
    float m_throttle; // +0x3C
    float m_torqueScale; // +0x40
    float m_boostTorqueScale; // +0x44
    float m_limiterTimer; // +0x48
};
