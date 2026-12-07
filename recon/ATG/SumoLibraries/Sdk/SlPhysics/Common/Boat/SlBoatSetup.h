#pragma once

#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

class SlXMLAttribute;

class BoatDriftSetup
{
public:
    BoatDriftSetup();
    // BoatDriftSetup();  // 0x004B9110
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BAAA0

    unsigned int m_mBAllowDrifting; // +0x0
    float m_mFRotationMaxAngleDegsPs; // +0x4
    float m_mFRotationMinAngleDegsPs; // +0x8
    float m_mFRotationAnglePower; // +0xC
    float m_mFRotationNoThrottleExtraAngleDegsPs; // +0x10
    float m_mFMaxAngleDegs; // +0x14
    float m_mFMinAngleDegs; // +0x18
    float m_mFExitAngleDegs; // +0x1C
    float m_mFSpringStrengthDefault; // +0x20
    float m_mFSpringDampeningDefault; // +0x24
    float m_mFSpringStrengthEnter; // +0x28
    float m_mFSpringDampeningEnter; // +0x2C
    float m_mFSpringStrengthExit; // +0x30
    float m_mFSpringDampeningExit; // +0x34
    float m_mFInAirControl; // +0x38
    float m_mFEnterPower; // +0x3C
    float m_mFEnterTimer; // +0x40
    float m_mFMinSpeedForDriftMph; // +0x44
    unsigned int m_mBAllowStartMidAir; // +0x48
    SlArcadeDriftStickRateSetup m_stickRate; // +0x4C
    SlArcadeDriftExtraRateSetup m_extraRate; // +0x60
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class BoatGeneralSetup
{
public:
    BoatGeneralSetup();
    // BoatGeneralSetup();  // 0x004B9AB0
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BC150

    SlSimdMath::SlVector4 m_mVCollisionMin; // +0x0
    SlSimdMath::SlVector4 m_mVCollisionMax; // +0x10
    float m_mFMass; // +0x20
    SlSimdMath::SlVector4 m_mVCenterOfMass; // +0x30
    SlSimdMath::SlVector4 m_mVInertiaTensor; // +0x40
    float m_barrelRollStrafeDist; // +0x50
    float m_barrelRollStrafeDistUp; // +0x54
    float m_barrelRollTime; // +0x58
    float m_extraRollFromSlideDegs; // +0x5C
    float m_extraRollFromSlideDegsDrifting; // +0x60
    float m_mFExtraRollSpringStiffness; // +0x64
    float m_mFExtraRollSpringDamping; // +0x68
    float m_extraRollMaxSpeedMph; // +0x6C
    float m_mFRestitution; // +0x70
    float m_mFFriction; // +0x74
    unsigned int m_rayCollisionFlags; // +0x78
    int m_shapeCollisionFlags; // +0x7C
    unsigned int m_keepFlowFlags; // +0x80
    unsigned int m_collisionFlags; // +0x84
    int m_bulletCollisionFilter; // +0x88
};

class BoatControlsSetup;

class BoatInAirSetup
{
public:
    BoatInAirSetup();
    // BoatInAirSetup();  // 0x004B93B0
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BB2E0

    float m_mFDampAccelRate; // +0x0
    float m_mFYawAngAccelRate; // +0x4
    float m_mFYawMaxAngVel; // +0x8
    unsigned int m_mBRightRollToUp; // +0xC
    float m_mFRollMaxAngVel; // +0x10
    float m_mFRollMinAngVelForBarrelRoll; // +0x14
    float m_mFPitchMaxAngVel; // +0x18
    float m_pitchMaxAngleDegs; // +0x1C
    float m_pitchMinAngleDegs; // +0x20
    float m_pitchDefaultDegs; // +0x24
    float m_mFPitchAngAccelRate; // +0x28
    float m_mFAfterTouchVelMul; // +0x2C
    float m_mFDragCoeff; // +0x30
    float m_mFHeightForUpwardsMin; // +0x34
    float m_mFHeightForUpwardsMax; // +0x38
    float m_mFAirDownForceCoeffUpwards; // +0x3C
    float m_mFAirDownForceCoeffDown; // +0x40
    float m_mFAirDownForceMaxSpeed; // +0x44
    const BoatControlsSetup * m_pControls; // +0x48
};

#include "SlPhysics/Common/SlCoreDataCurve.h"

class BoatOutboardMotorSetup
{
public:
    BoatOutboardMotorSetup();
    // BoatOutboardMotorSetup();  // 0x004B9200
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BAEE0

    float m_mFEngineInertia; // +0x0
    float m_mFEngineGearRatio; // +0x4
    float m_mFEngineIdleRPM; // +0x8
    float m_mFEngineMaxRPM; // +0xC
    float m_mFEngineMinRPM; // +0x10
    float m_mFEngineTorque; // +0x14
    float m_mFEngineAutoClutchRPM; // +0x18
    float m_mFEngineBrakeCoeff; // +0x1C
    float m_mFPropDragMul; // +0x20
    float m_mFTopSpeed; // +0x24
    SlCoreDataCurve m_mCPropSlipCurve; // +0x28
    float m_mFRudderDragConstant; // +0x50
    float m_mFRudderDragMaxSideSpeed; // +0x54
    SlSimdMath::SlVector4 m_mVForcePosition; // +0x60
    float m_mFMaxSteerAngleDegs; // +0x70
    float m_mFBrakeForce; // +0x74
    float m_mFReverseMaxSpeedMPH; // +0x78
    float m_mFReverseForce; // +0x7C
    float m_mFReverseSteerForce; // +0x80
    float m_mFAntiRoll; // +0x84
    float m_mFAntiPitch; // +0x88
    const BoatControlsSetup * m_pControls; // +0x8C
};

class BoatPokeSetup
{
public:
    struct HullPoke { float m_rearDisplacement; float m_sideDisplacement; float m_minSpeed; float m_maxSpeed; float m_maxAmount; float m_maxRadius; };
    BoatPokeSetup();
    // BoatPokeSetup();  // 0x004B9A40
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BBDB0

    float m_mFMotorRadius; // +0x0
    float m_mFMotorSlipScale; // +0x4
    float m_mFMotorMax; // +0x8
    HullPoke m_hulls[3]; // +0xC
};

#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"

struct WaterSurfaceProperties;
namespace SlSimdMath { class SlSimdFloat; }

class BoatWaterTestSetup
{
public:
    typedef int (*GetWaterPropertiesFn)(const SlSimdMath::SlVector4 &, const SlSimdMath::SlSimdFloat &, WaterSurfaceProperties &);
    typedef void (*GetWaterPropertiesBatchFn)(const SlSimdMath::SlVector4 *, const SlSimdMath::SlSimdFloat *, WaterSurfaceProperties **, unsigned int);
    BoatWaterTestSetup();
    // BoatWaterTestSetup();  // 0x004B9B60
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BC440

    GetWaterPropertiesFn m_pGetWaterProperties; // +0x0
    GetWaterPropertiesBatchFn m_pGetWaterPropertiesBatch; // +0x4
    float m_mFWaveLength; // +0x8
    float m_mFMaxWaveHeight; // +0xC
    float m_mFMinWaveHeight; // +0x10
    float m_mFSlideAngleForNoWaves; // +0x14
    float m_mFSpeedForMaxEffect; // +0x18
    unsigned int m_mBEnabled; // +0x1C
    unsigned int m_viscosityFlags1; // +0x20
    unsigned int m_viscosityFlags2; // +0x24
    BoatViscositySetup m_viscosity[4]; // +0x28
};
