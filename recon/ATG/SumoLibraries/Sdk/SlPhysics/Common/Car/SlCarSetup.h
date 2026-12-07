#pragma once
#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

class SlXMLAttribute;

class CarArcadeDriftConfig
{
public:
    CarArcadeDriftConfig();  // 0x004B9D70
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BE070

    unsigned int m_mBAllowDrift; // +0x0
    float m_mFSpeedMinForDrifting; // +0x4
    float m_extraBrakingMul; // +0x8
    unsigned int m_mBAllowStartMidAir; // +0xC
    float m_driftAngleDefault; // +0x10
    float m_driftAngleMin; // +0x14
    float m_fDriftAngleMax; // +0x18
    float m_mFEnterSpring; // +0x1C
    float m_mFEnterDampening; // +0x20
    float m_enterTime; // +0x24
    float m_mFDefaultSpring; // +0x28
    float m_mFDefaultDampening; // +0x2C
    float m_exitAngle; // +0x30
    float m_mFExitSpring; // +0x34
    float m_mFExitDampening; // +0x38
    float m_turnRateDefaultPower; // +0x3C
    float m_turnRateEnterPower; // +0x40
    float m_turnRateDefaultMin; // +0x44
    float m_turnRateDefaultMax; // +0x48
    float m_turnRateExitMin; // +0x4C
    float m_turnRateExitMax; // +0x50
    float m_turnRateExtraNoThrottle; // +0x54
    SlArcadeDriftStickRateSetup m_stickRate; // +0x58
    SlArcadeDriftExtraRateSetup m_extraRate; // +0x6C
};
#include "SlPhysics/Common/SlCoreDataCurve.h"

class CarControlSetup
{
public:
    CarControlSetup();  // 0x004BA4B0
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BD490

    SlCoreDataCurve m_maxSteerAtSpeed; // +0x0
    SlCoreDataCurve m_analogGradientCurves[7]; // +0x28
    float m_mFCarTiltControlPower; // +0x140
    float m_mFRestoreSteerSpeed; // +0x144
    float m_mFSteerSpeed; // +0x148
    float m_mFPedalSpeed; // +0x14C
    float m_mFHandbrakeSpeed; // +0x150
};

class CarDrivelineSetup
{
public:
    ~CarDrivelineSetup();  // 0x004AFA60
    CarDrivelineSetup();  // 0x004BA230
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BCEC0

    float m_mFDriveRatioFront; // +0x0
    float m_mFDiffLockingCoeffFront; // +0x4
    float m_mFDiffLockingCoeffRear; // +0x8
    float m_mF4WDDiffLockingCoeff; // +0xC
    float m_mFDiffInertia; // +0x10
    float m_mFFinalDriveRatio; // +0x14
    float m_finalDriveInertia; // +0x18
    float m_mFGearRatios[8]; // +0x1C
    unsigned int m_mUNumGears; // +0x3C
    float m_mFGearInertias[8]; // +0x40
    float m_mFClutchTimer; // +0x60
    float m_mFReverseClutchTimer; // +0x64
    float m_mFShiftUpRPM; // +0x68
    float m_mFShiftDownRPM; // +0x6C
    float m_mFEngineInertia; // +0x70
    float m_mFEngineBrakingCoeff; // +0x74
    float m_mFEngineIdleRPM; // +0x78
    float m_mFEngineAutoClutchRPM; // +0x7C
    SlCoreDataCurve m_torqueCurve; // +0x80
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class CarGeneralSetup
{
public:
    CarGeneralSetup();  // 0x004BA710
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BD7C0

    float m_mFMass; // +0x0
    SlSimdMath::SlVector4 m_mVCenterOfMass; // +0x10
    SlSimdMath::SlVector4 m_mVInertiaTensor; // +0x20
    SlSimdMath::SlVector4 m_mVCollisionMin; // +0x30
    SlSimdMath::SlVector4 m_mVCollisionMax; // +0x40
    float m_mFRestitution; // +0x50
    float m_mFFriction; // +0x54
    unsigned int m_mBRollStabiliser; // +0x58
    float m_mFMaxGravityAngleDegs; // +0x5C
    float m_mFMaxSpeedForMaxGravityMPH; // +0x60
    unsigned int m_mBAllowSelfRight; // +0x64
    unsigned int m_mBAutoHandbrake; // +0x68
    unsigned int m_mBWheelForceStabiliser; // +0x6C
    unsigned int m_mBAllowSuspensionHardCollision; // +0x70
    int m_integrationSubSteps; // +0x74
    unsigned int m_rayCollisionFlags; // +0x78
    unsigned int m_bulletCollisionMask; // +0x7C
    unsigned int m_collisionType; // +0x80
    unsigned int m_collisionFlags; // +0x84
    int m_collisionGroup; // +0x88
    unsigned int m_groundMaterial; // +0x8C
    unsigned int m_trackGravityMaterials; // +0x90
    unsigned int m_suspensionFlags; // +0x94
};

class CarInAirSetup
{
public:
    CarInAirSetup();  // 0x004B9D10
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BC740

    unsigned int m_mBOrientateUpWithSurface; // +0x0
    unsigned int m_mBOrientateFwdWithVelocity; // +0x4
    float m_airStabiliserBlendInTime; // +0x8
    float m_airStabiliserSpeedMul; // +0xC
    float m_airStabiliserMaxRotVelRadsSec; // +0x10
    unsigned int m_allowDamping; // +0x14
    float m_rollDampRatePs; // +0x18
    float m_yawDampRatePs; // +0x1C
    float m_pitchDampRatePs; // +0x20
    unsigned int m_mBAllowAftertouch; // +0x24
    float m_mFAftertouchAccelRadsPSPS; // +0x28
    float m_mFAftertouchMaxRadsPS; // +0x2C
    float m_barrelRollStrafeDist; // +0x30
    float m_barrelRollStrafeDistUp; // +0x34
    float m_barrelRollTime; // +0x38
};

class CarPowerSlideConfig
{
public:
    CarPowerSlideConfig();  // 0x004B9E90
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BDBD0

    unsigned int m_mBAllowPowerSlide; // +0x0
    char m_unknown4[0x4];
    unsigned int m_mBAllowSlideBasedOnControls; // +0x8
    float m_mFSlideStartBrakeAmount; // +0xC
    float m_mFSlideStartSteerAmount; // +0x10
    unsigned int m_mBAllowSlideLateralSpeed; // +0x14
    float m_mFSlideStartLateralSpeed; // +0x18
    float m_mFSlideHoldMinLateralSpeed; // +0x1C
    float m_mFMinTimeToStartSlide; // +0x20
    float m_mFSpeedMinForDrifting; // +0x24
    float m_mFSpeedMaintainScale; // +0x28
    float m_mFSpeedMaintainScaleNoAccel; // +0x2C
    float m_mFOppSteerTorqueAtMaxAngle; // +0x30
    float m_mFOppSteerMaxAngle; // +0x34
    float m_mFOppSteerTorqueAtMaxAngleBraking; // +0x38
    float m_mFOppSteerMaxAngleBraking; // +0x3C
    float m_mFSteerTorque; // +0x40
    float m_mFSteerMaxAngle; // +0x44
    float m_mFSteerTorqueBraking; // +0x48
    float m_mFSteerMaxAngleBraking; // +0x4C
    float m_mFSelfRestoreTorque; // +0x50
    float m_mFSelfRestoreMaxAngle; // +0x54
    float m_mFSideDampingAccel; // +0x58
    float m_mFSideDampingNoAccel; // +0x5C
};

class CarTyreSetup
{
public:
    // m_mUTyreFrictionType ("m_uTyreFrictionType"). Guessed: the names (the friction classes).
    enum
    {
        kTyreFriction_Brush = 0,
        kTyreFriction_Arcade = 1,
        kTyreFriction_SemiEmperical = 2
    };

    CarTyreSetup();  // 0x004B9FF0
    void SerialiseSetup(SlXMLAttribute*, unsigned int, unsigned int);  // 0x004BC980

    SlCoreDataCurve m_slipRatioCurve; // +0x0
    SlCoreDataCurve m_slipAngleCurve; // +0x28
    unsigned int m_mUTyreFrictionType; // +0x50
    unsigned int m_mUTyreCurveType; // +0x54
    float m_mFSemiEmpericalPeakSlipRatio; // +0x58
    float m_mFSemiEmpericalPeakSlipAngleDegs; // +0x5C
    float m_mFBrushPeakSlipRatio; // +0x60
    float m_mFBrushPeakSlipAngleDegs; // +0x64
};

#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"

class CarSetup
{
public:
    ~CarSetup();  // 0x004AF900
    CarSetup();  // 0x004BA7C0
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BE460

    CarTyreSetup m_tyres[2]; // +0x0
    CarWheelSetup m_wheels[4]; // +0xD0
    CarDrivelineSetup m_driveline; // +0x310
    CarControlSetup m_control; // +0x3B8
    CarGeneralSetup m_general; // +0x510
    CarAerodynamicsSetup m_aerodynamics; // +0x5B0
    CarPowerSlideConfig m_powerSlide; // +0x5F0
    CarArcadeDriftConfig m_arcadeDrift; // +0x650
    CarNitroConfig m_nitro; // +0x6CC
    CarWeightTransferSetup m_weightTransfer; // +0x6E4
    CarInAirSetup m_inAir; // +0x700
};
