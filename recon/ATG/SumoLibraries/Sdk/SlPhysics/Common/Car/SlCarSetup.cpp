// The car physics setup's defaults: the constructors of the setup groups (in-air, arcade drift, power
// slide, wheel, tyre, driveline, control, general) and of the whole car setup.
#include "SlMemory/Common/SlMemory.h"

#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"

#include "SlPhysics/Common/Car/SlCarSetup.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"
#include "SlMaths/Common/SlMathsConstants.h"

float g_CarInAirSetup_aftertouchMax = 0.43633232f;      // 0x00BC33D8 25 degrees (in radians) per second
// tuning defaults kept in writable data
float g_CarInAirSetup_aftertouchAccel = 0.34906584f;     // 0x00BC3404 20 degrees (in radians) per second per second

CarInAirSetup::CarInAirSetup()
{
	m_mBOrientateUpWithSurface = 0;
	m_mBOrientateFwdWithVelocity = 0;
	m_airStabiliserBlendInTime = 0.5f;
	m_airStabiliserSpeedMul = 4.0f;
	m_airStabiliserMaxRotVelRadsSec = kHalfPi;
	m_allowDamping = 0;
	m_rollDampRatePs = 0.5f;
	m_yawDampRatePs = 0.0f;
	m_pitchDampRatePs = 0.5f;
	m_mBAllowAftertouch = 0;
	m_mFAftertouchAccelRadsPSPS = g_CarInAirSetup_aftertouchAccel;
	m_mFAftertouchMaxRadsPS = g_CarInAirSetup_aftertouchMax;
	m_barrelRollStrafeDist = g_SlSharedFloat_7;
	m_barrelRollStrafeDistUp = 0.0f;
	m_barrelRollTime = 0.8f;
}

CarArcadeDriftConfig::CarArcadeDriftConfig()
{
	m_mBAllowDrift = 1;
	m_mFSpeedMinForDrifting = 30.0f;
	m_extraBrakingMul = 1.25f;
	m_mBAllowStartMidAir = 0;
	m_driftAngleDefault = 45.0f;
	m_driftAngleMin = 25.0f;
	m_fDriftAngleMax = 55.0f;
	m_mFEnterSpring = 0.5f;
	m_mFEnterDampening = 0.15f;
	m_enterTime = 0.5f;
	m_mFDefaultSpring = 0.25f;
	m_mFDefaultDampening = 0.125f;
	m_exitAngle = 3.0f;
	m_mFExitSpring = 2.0f;
	m_mFExitDampening = 0.25f;
	m_turnRateDefaultPower = 1.0f;
	m_turnRateEnterPower = 2.5f;
	m_turnRateDefaultMin = 0.0f;
	m_turnRateDefaultMax = 75.0f;
	m_turnRateExitMin = 0.0f;
	m_turnRateExitMax = 40.0f;
	m_turnRateExtraNoThrottle = 15.0f;
	m_stickRate.m_turnRateAccelNoSteer = 1.5f;
	m_stickRate.m_turnRateAccelCounterSteer = 2.0f;
	m_stickRate.m_turnRateAccelSteer = 4.0f;
	m_stickRate.m_turnRateRateRange = g_SlSharedFloat_0_75;
	m_stickRate.m_turnRateOverRateAccel = 0.5f;
	m_extraRate.m_stickAdjust = g_SlSharedFloat_0_3;
	m_extraRate.m_distanceBeforeStart = 0.0f;
	m_extraRate.m_blendInDistance = 100.0f;
	m_extraRate.m_blendInPower = 1.2f;
}

CarPowerSlideConfig::CarPowerSlideConfig()
{
	m_mBAllowPowerSlide = 0;
	m_mBAllowSlideBasedOnControls = 1;
	m_mFSlideStartBrakeAmount = 0.1f;
	m_mFSlideStartSteerAmount = 0.1f;
	m_mBAllowSlideLateralSpeed = 1;
	m_mFSlideStartLateralSpeed = 10.0f;
	m_mFSlideHoldMinLateralSpeed = 2.0f;
	m_mFMinTimeToStartSlide = 0.2f;
	m_mFSpeedMinForDrifting = 40.0f;
	m_mFSpeedMaintainScale = 0.9f;
	m_mFSpeedMaintainScaleNoAccel = 0.0f;
	m_mFOppSteerTorqueAtMaxAngle = 3.0f;
	m_mFOppSteerMaxAngle = 10.0f;
	m_mFOppSteerTorqueAtMaxAngleBraking = 2.0f;
	m_mFOppSteerMaxAngleBraking = 10.0f;
	m_mFSteerTorque = 3.0f;
	m_mFSteerMaxAngle = 30.0f;
	m_mFSteerTorqueBraking = 1.0f;
	m_mFSteerMaxAngleBraking = 30.0f;
	m_mFSelfRestoreTorque = -0.75f;
	m_mFSelfRestoreMaxAngle = 60.0f;
	m_mFSideDampingAccel = 0.1f;
	m_mFSideDampingNoAccel = 0.5f;
}

CarWheelSetup::CarWheelSetup()
{
	m_mFMaxSteerAngle = 35.0f;
	m_mFFwdFrictionMul = 2.0f;
	m_mFFwdFrictionMulBrake = 4.0f;
	m_mFSideFrictionMul = 2.0f;
	m_mFSideFrictionMulReverse = 4.0f;
	m_mFWheelRadiusLogic = 0.35f;
	m_mFWheelRadiusGraphical = 0.35f;
	m_mFWheelInertia = 10.0f;
	m_mFWheelWidth = 0.25f;
	m_mFBrakeTorque = 10000.0f;
	m_mFHandbrakeTorque = 0.0f;
	m_mFRollingResistanceForce = 175.0f;
	m_mFCamber = 0.0f;
	m_mFToe = 0.0f;
	m_skidAngleStart = 20.0f;
	m_skidAngleFull = 45.0f;
	m_surfacePhaseRate = 1.0f;
}

CarTyreSetup::CarTyreSetup()
{
	float samples[10];
	samples[0] = 0.0f;
	samples[1] = 1.0f;
	samples[2] = 0.95f;
	samples[3] = 0.9f;
	samples[4] = 0.85f;
	samples[5] = 0.8f;
	samples[6] = g_SlSharedFloat_0_75;
	samples[7] = 0.7f;
	samples[8] = 0.65f;
	samples[9] = 0.6f;
	m_slipRatioCurve.Initialise(10, samples);
	m_slipRatioCurve.SetXLimits(0.0f, 0.55f);
	m_slipRatioCurve.m_fYScale = 1.0f;
	samples[0] = 0.0f;
	samples[1] = 0.95f;
	samples[2] = 1.0f;
	samples[3] = 1.0f;
	samples[4] = 1.0f;
	samples[5] = 1.0f;
	samples[6] = 1.0f;
	samples[7] = 1.0f;
	samples[8] = 1.0f;
	samples[9] = 1.0f;
	m_slipAngleCurve.Initialise(10, samples);
	m_slipAngleCurve.SetXLimits(0.0f, g_SlSharedFloat_0_3);
	m_slipAngleCurve.m_fYScale = 1.0f;
	m_mUTyreFrictionType = kTyreFriction_Arcade;
	m_mUTyreCurveType = 0;
	m_mFSemiEmpericalPeakSlipRatio = 0.5f;
	m_mFSemiEmpericalPeakSlipAngleDegs = 90.0f;
	m_mFBrushPeakSlipRatio = 0.5f;
	m_mFBrushPeakSlipAngleDegs = 90.0f;
}

CarDrivelineSetup::~CarDrivelineSetup()
{
}

CarDrivelineSetup::CarDrivelineSetup()
{
	m_mFDriveRatioFront = 0.0f;
	m_mFDiffLockingCoeffFront = 1.0f;
	m_mFDiffLockingCoeffRear = 1.0f;
	m_mF4WDDiffLockingCoeff = 70.0f;
	m_mFDiffInertia = 0.01f;
	m_mFFinalDriveRatio = 5.74f;
	m_finalDriveInertia = 0.01f;
	m_mFGearRatios[0] = -6.0f;
	m_mFGearRatios[1] = 2.9f;
	m_mFGearRatios[2] = 1.9f;
	m_mFGearRatios[3] = 1.34f;
	m_mFGearRatios[4] = 1.05f;
	m_mFGearRatios[5] = 0.9f;
	m_mFGearRatios[6] = 0.8f;
	m_mFGearRatios[7] = 0.7f;
	m_mUNumGears = 5;
	m_mFGearInertias[0] = 0.01f;
	m_mFGearInertias[1] = 0.0004f;
	m_mFGearInertias[2] = 0.0005f;
	m_mFGearInertias[3] = 0.0006f;
	m_mFGearInertias[4] = 0.0007f;
	m_mFGearInertias[5] = 0.0008f;
	m_mFGearInertias[6] = 0.0009f;
	m_mFGearInertias[7] = 0.001f;
	m_mFClutchTimer = 0.25f;
	m_mFReverseClutchTimer = 0.01f;
	m_mFShiftUpRPM = 8500.0f;
	m_mFShiftDownRPM = 5400.0f;
	m_mFEngineInertia = 0.15f;
	m_mFEngineBrakingCoeff = 1.0f;
	m_mFEngineIdleRPM = 800.0f;
	m_mFEngineAutoClutchRPM = 1250.0f;
	float torque[10];
	torque[0] = 175.0f;
	torque[1] = 180.0f;
	torque[2] = 195.0f;
	torque[3] = 200.0f;
	torque[4] = 203.0f;
	torque[5] = 203.0f;
	torque[6] = 210.0f;
	torque[7] = 203.0f;
	torque[8] = 190.0f;
	torque[9] = 176.0f;
	m_torqueCurve.Initialise(10, torque);
	m_torqueCurve.SetXLimits(650.0f, 8800.0f);
	m_torqueCurve.m_fYScale = 1.0f;
}

CarControlSetup::CarControlSetup()
{
	m_mFRestoreSteerSpeed = 0.15f;
	m_mFSteerSpeed = 0.355f;
	m_mFPedalSpeed = 0.1f;
	m_mFHandbrakeSpeed = 0.2f;
	float samples[10];
	samples[0] = 1.0f;
	samples[1] = 0.911f;
	samples[2] = 0.822f;
	samples[3] = 0.733f;
	samples[4] = 0.645f;
	samples[5] = 0.556f;
	samples[6] = 0.467f;
	samples[7] = 0.37f;
	samples[8] = 0.29f;
	samples[9] = 0.201f;
	m_maxSteerAtSpeed.Initialise(10, samples);
	m_maxSteerAtSpeed.SetXLimits(30.0f, 140.0f);
	m_maxSteerAtSpeed.m_fYScale = 1.0f;
	samples[0] = 0.0f;
	samples[1] = 0.11f;
	samples[2] = 0.22f;
	samples[3] = 0.33f;
	samples[4] = 0.44f;
	samples[5] = 0.55f;
	samples[6] = 0.66f;
	samples[7] = 0.77f;
	samples[8] = 0.88f;
	samples[9] = 1.0f;
	for (int i = 0; i < 7; ++i)
	{
		m_analogGradientCurves[i].Initialise(10, samples);
		m_analogGradientCurves[i].SetXLimits(0.0f, 1.0f);
		m_analogGradientCurves[i].m_fYScale = 1.0f;
	}
	m_mFCarTiltControlPower = 1.2f;
}

CarGeneralSetup::CarGeneralSetup()
{
	m_mFMass = 1000.0f;
	SlSimdMath::SlVec(0.0f, 0.4f, 0.0f, 0.0f).Store(m_mVCenterOfMass);
	SlSimdMath::SlVec(0.5f, 1.59f, 0.5f, 0.0f).Store(m_mVInertiaTensor);
	SlSimdMath::SlVec(-0.9f, 0.3f, -2.1f, 0.0f).Store(m_mVCollisionMin);
	SlSimdMath::SlVec(0.9f, 1.25f, 1.9f, 0.0f).Store(m_mVCollisionMax);
	m_mFRestitution = 0.0f;
	m_mFFriction = 0.25f;
	m_mBRollStabiliser = 1;
	m_mFMaxGravityAngleDegs = 10.0f;
	m_mFMaxSpeedForMaxGravityMPH = 30.0f;
	m_mBAllowSelfRight = 1;
	m_mBAutoHandbrake = 1;
	m_mBWheelForceStabiliser = 1;
	m_mBAllowSuspensionHardCollision = 1;
	m_integrationSubSteps = 1;
	m_rayCollisionFlags = 0xFFFFFFFF;
	m_bulletCollisionMask = 0;
	m_collisionType = 1;
	m_collisionFlags = 0xFFFFFFFF;
	m_collisionGroup = 0;
	m_groundMaterial = 0xFFFFFFFF;
	m_trackGravityMaterials = 0;
	m_suspensionFlags = 0;
}

CarSetup::~CarSetup()
{
}

CarSetup::CarSetup()
{
	m_wheels[2].m_mFHandbrakeTorque = 20000.0f;
	m_wheels[3].m_mFHandbrakeTorque = 20000.0f;
	SlSimdMath::SlVec(0.77f, 0.52f, 1.31f, 0.0f).Store(m_wheels[0].m_suspension.m_mVHardPoint);
	SlSimdMath::SlVec(-0.77f, 0.52f, 1.31f, 0.0f).Store(m_wheels[1].m_suspension.m_mVHardPoint);
	SlSimdMath::SlVec(0.77f, 0.52f, -1.3f, 0.0f).Store(m_wheels[2].m_suspension.m_mVHardPoint);
	SlSimdMath::SlVec(-0.77f, 0.52f, -1.3f, 0.0f).Store(m_wheels[3].m_suspension.m_mVHardPoint);
	m_wheels[2].m_mFSideFrictionMul = static_cast<float>(m_wheels[2].m_mFSideFrictionMul * 1.1f);
	m_wheels[3].m_mFSideFrictionMul = static_cast<float>(m_wheels[3].m_mFSideFrictionMul * 1.1f);
	m_wheels[2].m_suspension.m_mFAntiPitch *= m_wheels[3].m_suspension.m_mFAntiRoll;
	m_wheels[3].m_suspension.m_mFAntiPitch *= m_wheels[3].m_suspension.m_mFAntiRoll;
	m_tyres[0].m_slipAngleCurve.SetXLimits(0.0f, 2.0f);
	m_tyres[1].m_slipAngleCurve.SetXLimits(0.0f, 1.0f);
}
