#pragma once
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"

class BoatOutboardMotorSetup;
class BoatPhysicsWaterTest;
class SlBody;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

class BoatOutboardMotor
{
public:
    void Reset();
    void UpdateSetup(BoatPhysicsWaterTest *, SlSimdMath::SlSimdFloat *, WaterSurfaceProperties **);
    void CalcForces(float, const WaterSurfaceProperties &);
    void ApplyForces(float);
    float CalculatePitchFromSpeed(float speed) const;
    void UpdateTransform(float);
    void UpdateEngine(float);
    void UpdateClutch(float, float, float);
    void CalculateIdleThrottle();
    void UpdateProp(float);
    void CalcPropSlip();
    float GetAndCalcNoSlipSteerAngle() const;
    explicit BoatOutboardMotor(SlBody *body) : m_pWaterTest(0), m_pBody(body), m_pSetup(0), m_water(0) {}
    // Reset();  // 0x004CC780
    // UpdateSetup(BoatPhysicsWaterTest*, SlSimdMath::SlSimdFloat*, WaterSurfaceProperties**);  // 0x004CC8E0
    // CalcForces(float, const WaterSurfaceProperties&);  // 0x004CC9A0
    // ApplyForces(float);  // 0x004CCA10
    // UpdateTransform(float);  // 0x004CD030
    // UpdateEngine(float);  // 0x004CDC80
    // UpdateClutch(float, float, float);  // 0x004CDEE0
    // CalculateIdleThrottle();  // 0x004CE010
    // UpdateProp(float);  // 0x004CE080
    // CalcPropSlip();  // 0x004CE250
    // GetAndCalcNoSlipSteerAngle() const;  // 0x004CE320

    BoatPhysicsWaterTest * m_pWaterTest; // +0x0
    SlBody * m_pBody; // +0x4
    const BoatOutboardMotorSetup * m_pSetup; // +0x8
    WaterSurfaceProperties m_water; // +0x10
    SlSimdMath::SlVector4 m_forcePosition; // +0xC0
    SlSimdMath::SlVector4 m_forceOffset; // +0xD0
    SlSimdMath::SlVector4 m_velocity; // +0xE0
    SlSimdMath::SlVector4 m_flow; // +0xF0
    SlSimdMath::SlVector4 m_thrustDirection; // +0x100
    SlSimdMath::SlVector4 m_rudderSide; // +0x110
    SlSimdMath::SlVector4 m_rudderForce; // +0x120
    SlSimdMath::SlVector4 m_thrustForce; // +0x130
    SlSimdMath::SlVector4 m_brakeForce; // +0x140
    SlSimdMath::SlVector4 m_waterNormal; // +0x150
    SlSimdMath::SlVector4 m_waterUp; // +0x160
    SlSimdMath::SlVector4 m_waterForward; // +0x170
    SlSimdMath::SlVector4 m_waterRight; // +0x180
    float m_density; // +0x190
    float m_tilt; // +0x194
    float m_steer; // +0x198
    float m_throttle; // +0x19C
    float m_brake; // +0x1A0
    float m_depth; // +0x1A4
    float m_steerAngle; // +0x1A8
    float m_rudderAngle; // +0x1AC
    float m_steerReduction; // +0x1B0
    float m_topSpeedMul; // +0x1B4
    unsigned int m_braking; // +0x1B8
    unsigned int m_fullAntiRoll; // +0x1BC
    unsigned int m_fullAntiPitch; // +0x1C0
    unsigned int m_noRudder; // +0x1C4
    float m_clutchSlip; // +0x1C8
    float m_engineSpeed; // +0x1CC
    float m_engineInertia; // +0x1D0
    float m_propSpeed; // +0x1D4
    float m_propSlip; // +0x1D8
    float m_propSlipRatio; // +0x1DC
    float m_waterSpeed; // +0x1E0
    float m_propWaterSpeed; // +0x1E4
    float m_propForce; // +0x1E8
    float m_thrustMul; // +0x1EC
    float m_torqueMul; // +0x1F0
    float m_boostTorqueMul; // +0x1F4
    float m_minAntiPitch; // +0x1F8
    float m_minAntiRoll; // +0x1FC
    float m_propPitch; // +0x200
    unsigned int m_applyForces; // +0x204
    float m_idleThrottle; // +0x208
    float m_topSpeed; // +0x20C
    float m_inverseGearRatio; // +0x210
    float m_maxEngineSpeed; // +0x214
};
