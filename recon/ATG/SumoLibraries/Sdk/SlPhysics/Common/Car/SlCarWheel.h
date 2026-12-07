#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Car/WheelSurface.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

struct WheelSurfaceInput;
struct WheelSurfaceResult;

void DefaultSurfaceFunction(const WheelSurfaceInput& input, WheelSurfaceResult& result);  // 0x004D94C0

class CarTyreModel;
class CarTyreSetup;
class CarWheelSetup;
class SlBody;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class CarWheel : public CarDriveLineComponent
{
public:
    CarWheel(SlBody &);
    void UpdateEffectiveInertia();
    static float SignedAngle(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, float);
    static void CalcTyreAxes(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &);
    void Reset();
    float SetContact(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, SlBody *, unsigned int, unsigned int, float);
    void CalcTyreVelocity();
    void CalcTyreDirection();
    void CalcTyreVelContributions();
    void CalcInputTorques(float);
    void CalcZeroSlipAngle();
    void CalcSlipRatio(float);
    void CalcTyreFriction();
    void CalcTyreCurveAndForces();
    void CalcForceStability(float);
    void CalcSkidRatio();
    void ApplyForces(float);
    void SetDriveInertia(float, float);
    ~CarWheel();
    // UpdateEffectiveInertia();  // 0x004D2B00
    // SignedAngle(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);  // 0x004D2BA0
    // CalcTyreAxes(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x004D2C80
    // ~CarWheel();  // 0x004D2E10
    // ~CarWheel();  // 0x004D2E60
    void UpdateSetup();  // 0x004D2E70
    // Reset();  // 0x004D2FC0
    // SetContact(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlBody*, unsigned int, unsigned int, float);  // 0x004D31B0
    // CalcTyreVelocity();  // 0x004D3350
    void CalcAndApplyForces(float, float);  // 0x004D3500
    // CalcTyreDirection();  // 0x004D35C0
    // CalcTyreVelContributions();  // 0x004D3770
    // CalcInputTorques(float);  // 0x004D37E0
    void CalculateMinAndMaxVelsForAids();  // 0x004D3A50
    // CalcZeroSlipAngle();  // 0x004D3AD0
    // CalcSlipRatio(float);  // 0x004D3B70
    // CalcTyreFriction();  // 0x004D3D60
    // CalcTyreCurveAndForces();  // 0x004D3DE0
    // CalcForceStability(float);  // 0x004D4010
    // CalcSkidRatio();  // 0x004D41E0
    // ApplyForces(float);  // 0x004D4350
    void UpdateGfxRotation(float);  // 0x004D4500
    // SetDriveInertia(float, float);  // 0x004DB060
    float GetSkidLeftWidth() const;  // 0x007B22F0
    float GetSkidRightWidth() const;  // 0x007B2330

    CarWheelSetup * m_pSetup; // +0x20
    CarTyreSetup * m_pTyreSetup; // +0x24
    CarTyreModel * m_pTyreModel; // +0x28
    SlBody * m_pBody; // +0x2C
    WheelSurfaceFunction m_pSurfaceFunction; // +0x30
    float m_rollScale; // +0x34
    int m_isLeft; // +0x38
    float m_maxSteerAngle; // +0x3C
    float m_camber; // +0x40
    float m_cosCamber; // +0x44
    float m_sinCamber; // +0x48
    float m_toeAngle; // +0x4C
    int m_active; // +0x50
    float m_impulseDenominator; // +0x54
    float m_inverseRadius; // +0x58
    unsigned int m_contactFlags; // +0x5C
    unsigned int m_debugColour; // +0x60
    int m_upright; // +0x64
    float m_contactSpeed; // +0x68
    float m_forwardSpeed; // +0x6C
    float m_previousForwardSpeed; // +0x70
    float m_sideSpeed; // +0x74
    float m_lowSpeedSlip; // +0x78
    float m_load; // +0x7C
    float m_rollAngle; // +0x80
    float m_slipAngle; // +0x84
    float m_zeroSlipAngle; // +0x88
    float m_slipRatio; // +0x8C
    float m_unknown90; // +0x90
    float m_maxSideForce; // +0x94
    float m_maxForwardForce; // +0x98
    float m_sideForce; // +0x9C
    float m_forwardForce; // +0xA0
    float m_unlimitedSideForce; // +0xA4
    float m_unlimitedForwardForce; // +0xA8
    float m_forwardForceLimit; // +0xAC
    float m_sideForceLimit; // +0xB0
    float m_frictionScale; // +0xB4
    float m_forwardGripMul; // +0xB8
    float m_sideGripMul; // +0xBC
    float m_forwardFriction; // +0xC0
    float m_sideFriction; // +0xC4
    float m_maxVelocityForAids; // +0xC8
    float m_minVelocityForAids; // +0xCC
    float m_camberAngle; // +0xD0
    float m_surfacePhase; // +0xD4
    float m_surfaceHeight; // +0xD8
    float m_slideSkid; // +0xDC
    float m_spinSkid; // +0xE0
    float m_gripScale; // +0xE4
    float m_slideGrip; // +0xE8
    float m_inverseSkidAngleRange; // +0xEC
    float m_handbrake; // +0xF0
    float m_brake; // +0xF4
    float m_steerAngle; // +0xF8
    float m_angle; // +0xFC
    float m_driveTorque; // +0x100
    float m_driveInertia; // +0x104
    float m_inverseEffectiveInertia; // +0x108
    float m_effectiveInertia; // +0x10C
    float m_stabilityInertia; // +0x110
    float m_peakInertiaMix; // +0x114
    float m_peakInertia; // +0x118
    float m_brakeTorque; // +0x11C
    float m_handbrakeTorque; // +0x120
    int m_locked; // +0x124
    float m_minAntiRoll; // +0x128
    float m_minAntiPitch; // +0x12C
    unsigned int m_surface; // +0x130
    unsigned int m_surfaceType; // +0x134
    unsigned int m_surfaceAssumed; // +0x138
    SlBody * m_pContactBody; // +0x13C
    SlSimdMath::SlVector4 m_contactPoint; // +0x140
    SlSimdMath::SlVector4 m_up; // +0x150
    SlSimdMath::SlVector4 m_sideForcePosition; // +0x160
    SlSimdMath::SlVector4 m_forwardForcePosition; // +0x170
    SlSimdMath::SlVector4 m_groundVelocity; // +0x180
    SlSimdMath::SlVector4 m_groundAngularVelocity; // +0x190
    SlSimdMath::SlVector4 m_pointVelocity; // +0x1A0
    SlSimdMath::SlVector4 m_rollAxis; // +0x1B0
    SlSimdMath::SlVector4 m_contactSide; // +0x1C0
    SlSimdMath::SlVector4 m_slideDirection; // +0x1D0
};
