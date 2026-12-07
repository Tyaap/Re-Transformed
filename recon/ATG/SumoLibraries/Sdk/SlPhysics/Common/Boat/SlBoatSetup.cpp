// The default tuning of the boat physics. The setup is later replaced from the XML (see
// SlBoatSetupSaveLoad.cpp). The curves' sample tables are stack arrays copied by Initialise.
#include "SlMemory/Common/SlMemory.h"
#include "BoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"
#include "SlMaths/Common/SlMathsConstants.h"

// Tuning constants.
float g_SlBoatSetup_brakeDownForceCoeff = 9.0f;   // 0x00BBF89C 9.0
float g_SlSharedFloat_7 = 7.0f;   // 0x00BC04AC (shared: boat buoyancy/general, car in-air setups)

SlArcadeDriftStickRateSetup::SlArcadeDriftStickRateSetup()
{
	m_turnRateAccelNoSteer = 1.0f;
	m_turnRateAccelCounterSteer = 1.0f;
	m_turnRateAccelSteer = 4.0f;
	m_turnRateRateRange = 0.7f;
	m_turnRateOverRateAccel = g_SlSharedFloat_0_3;
}

SlArcadeDriftExtraRateSetup::SlArcadeDriftExtraRateSetup()
{
	m_stickAdjust = 0.5f;
	m_distanceBeforeStart = 0.0f;
	m_blendInDistance = 100.0f;
	m_blendInPower = 1.2f;
}

BoatDriftSetup::BoatDriftSetup()
{
	m_mBAllowDrifting = 0;
	m_mFRotationMaxAngleDegsPs = 60.0f;
	m_mFRotationMinAngleDegsPs = 0.0f;
	m_mFRotationAnglePower = 1.0f;
	m_mFRotationNoThrottleExtraAngleDegsPs = 15.0f;
	m_mFMaxAngleDegs = 55.0f;
	m_mFMinAngleDegs = 25.0f;
	m_mFExitAngleDegs = 5.0f;
	m_mFSpringStrengthDefault = g_SlSharedFloat_0_3;
	m_mFSpringDampeningDefault = 0.12f;
	m_mFSpringStrengthEnter = 0.8f;
	m_mFSpringDampeningEnter = 0.15f;
	m_mFSpringStrengthExit = 0.6f;
	m_mFSpringDampeningExit = 0.15f;
	m_mFInAirControl = 0.5f;
	m_mFEnterPower = 1.0f;
	m_mFEnterTimer = 0.5f;
	m_mFMinSpeedForDriftMph = 30.0f;
	m_mBAllowStartMidAir = 0;
	m_extraRate.m_stickAdjust = 0.25f;
	m_extraRate.m_distanceBeforeStart = 0.0f;
	m_extraRate.m_blendInDistance = 100.0f;
	m_extraRate.m_blendInPower = 1.4f;
}

BoatOutboardMotorSetup::BoatOutboardMotorSetup()
{
	m_mFEngineInertia = 1.0f;
	m_mFEngineGearRatio = 0.5f;
	m_mFEngineIdleRPM = 700.0f;
	m_mFEngineMaxRPM = 6000.0f;
	m_mFEngineMinRPM = 500.0f;
	m_mFEngineTorque = 900.0f;
	m_mFEngineAutoClutchRPM = 900.0f;
	m_mFEngineBrakeCoeff = g_SlBoatSetup_brakeDownForceCoeff;
	m_mFPropDragMul = g_SlSharedFloat_0_3;
	m_mFTopSpeed = 90.0f;
	const float slip[2] = { 0.0f, 5.0f };
	m_mCPropSlipCurve.Initialise(2, slip);
	m_mCPropSlipCurve.SetXLimits(0.0f, 0.2f);
	m_mCPropSlipCurve.m_fYScale = 1.0f;
	m_mFRudderDragConstant = 0.15f;
	m_mFRudderDragMaxSideSpeed = 15.0f;
	SlSimdMath::SlVec(0.0f, -0.2f, -1.4f, 1.0f).Store(m_mVForcePosition);
	m_mFMaxSteerAngleDegs = 60.0f;
	m_mFBrakeForce = 10000.0f;
	m_mFReverseMaxSpeedMPH = 15.0f;
	m_mFReverseForce = 5000.0f;
	m_mFReverseSteerForce = 3000.0f;
	m_mFAntiRoll = 0.0f;
	m_mFAntiPitch = 0.0f;
	m_pControls = 0;
}

BoatInAirSetup::BoatInAirSetup()
{
	m_mFDampAccelRate = 15.0f;
	m_mFYawAngAccelRate = 2.0f;
	m_mFYawMaxAngVel = 1.25f;
	m_mBRightRollToUp = 1;
	m_mFRollMaxAngVel = kPi;
	m_mFRollMinAngVelForBarrelRoll = 4.712389f;
	m_mFPitchMaxAngVel = g_SlSharedFloat_0_75;
	m_pitchMaxAngleDegs = 5.0f;
	m_pitchMinAngleDegs = 25.0f;
	m_pitchDefaultDegs = 15.0f;
	m_mFPitchAngAccelRate = 2.0f;
	m_mFAfterTouchVelMul = 0.5f;
	m_mFDragCoeff = 0.0f;
	m_mFHeightForUpwardsMin = 0.5f;
	m_mFHeightForUpwardsMax = 1.5f;
	m_mFAirDownForceCoeffUpwards = g_SlBoatSetup_brakeDownForceCoeff;
	m_mFAirDownForceCoeffDown = 2.0f;
	m_mFAirDownForceMaxSpeed = 90.0f;
	m_pControls = 0;
}

BoatControlsSetup::BoatControlsSetup()
{
	m_mFNitroSpeed = 0.2f;
	m_mFRestoreSteerSpeed = 0.05f;
	m_mFSteerSpeed = 0.1f;
	m_mFThrottleSpeed = 0.1f;
	const float preserve[3] = { 0.05f, 0.25f, 0.95f };
	m_forwardPreseve.Initialise(3, preserve);
	m_forwardPreseve.SetXLimits(0.0f, 50.0f);
	m_mFMaxSpeedPreserveMPH = 50.0f;
	const float reduce[10] = { 1.00867f, 0.99506f, 0.82029f, 0.60757f, 0.41233f,
							  0.29803f, 0.23754f, 0.20923f, 0.20923f, 0.20451f };
	m_steerReduce.Initialise(10, reduce);
	m_steerReduce.SetXLimits(0.0f, 100.0f);
	for (int i = 0; i < 7; ++i)
	{
		m_controlMapPower[i] = 1.5f;
	}
	m_mFTiltControlPower = 1.2f;
	const float turn[10] = { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f };
	m_maxTurnAngle.Initialise(10, turn);
	m_maxTurnAngle.SetXLimits(0.0f, 40.0f);
	m_mFMaxTurnAngleNoThrottleMul = 2.0f;
}

BoatBuoyancySetup::BoatBuoyancySetup()
{
	m_mFAntiRoll = 0.0f;
	m_mFAntiPitch = 0.0f;
	SlSimdMath::SlVec(-0.78f, -0.3f, -1.22f, 0.0f).Store(m_mVBuoyancyShapeMin);
	SlSimdMath::SlVec(0.78f, 0.6f, 1.4f, 0.0f).Store(m_mVBuoyancyShapeMax);
	m_mFDragPower = 2.0f;
	m_mFLongitudinalDrag = 1.0f;
	m_mBNeverApplyBelowCOM = 1;
	m_mFBuoyancyDragInCorner = 3.0f;
	m_mFMaxDragSpeedIntoWaterCorner = 10.0f;
	m_mFBuoyancyDragOutCOM = g_SlSharedFloat_7;
	m_mFMaxDragSpeedOutOfWaterCOM = 10.0f;
	m_mFRotationalDragMaxSpeed = 3.0f;
	m_mFRotationalDragConstant = 20.0f;
	m_mFRotationalAngleMaxDrag = 30.0f;
	m_mFTimeInAirForZeroDrag = 1.0f;
	m_mFMaxDepthBeforeDragReset = 2.0f;
	m_mFTimeAfterLandingForZeroDrag = 1.0f;
	const float buoyancy[2] = { 0.0f, 0.8f };
	m_mCBuoyancyMul.Initialise(2, buoyancy);
	m_mCBuoyancyMul.SetXLimits(0.0f, 1.0f);
	const float lateral[10] = { 0.0f, 0.07288f, 0.14133f, 0.20505f, 0.26366f,
							   0.31666f, 0.3634f, 0.40286f, 0.43333f, 0.45f };
	m_mCLateralDragCoeff.Initialise(10, lateral);
	m_mCLateralDragCoeff.SetXLimits(0.0f, g_SlSharedFloat_0_3);
	m_mFLateralDragMaxSideSpeed = 15.0f;
	m_mFLateralDragMaxSideSpeedCOM = 15.0f;
	m_mFSlowSpeedBuoyancyMul = g_SlSharedFloat_0_3;
	m_mFSpeedForSlowBuoyancyMph = 20.0f;
}

BoatPokeSetup::BoatPokeSetup()
{
	m_mFMotorRadius = 1.7f;
	m_mFMotorSlipScale = 0.4f;
	m_mFMotorMax = 0.5f;
	for (int i = 0; i < 3; ++i)
	{
		m_hulls[i].m_rearDisplacement = 1.0f;
		m_hulls[i].m_sideDisplacement = 0.0f;
		m_hulls[i].m_minSpeed = 10.0f;
		m_hulls[i].m_maxSpeed = 40.0f;
		m_hulls[i].m_maxAmount = 0.0f;
		m_hulls[i].m_maxRadius = 0.0f;
	}
}

BoatGeneralSetup::BoatGeneralSetup()
{
	SlSimdMath::SlVec(-0.78f, -0.15f, -1.22f, 0.0f).Store(m_mVCollisionMin);
	SlSimdMath::SlVec(0.78f, 0.79f, 1.4f, 0.0f).Store(m_mVCollisionMax);
	m_mFMass = 400.0f;
	SlSimdMath::SlVec(0.0f, 0.1f, 0.0f, 0.0f).Store(m_mVCenterOfMass);
	SlSimdMath::SlVec(0.65f, 1.4f, 0.65f, 0.0f).Store(m_mVInertiaTensor);
	m_barrelRollStrafeDist = g_SlSharedFloat_7;
	m_barrelRollStrafeDistUp = 0.0f;
	m_barrelRollTime = 0.8f;
	m_extraRollFromSlideDegs = 25.0f;
	m_extraRollFromSlideDegsDrifting = 35.0f;
	m_mFExtraRollSpringStiffness = 30.0f;
	m_mFExtraRollSpringDamping = 10.0f;
	m_extraRollMaxSpeedMph = 50.0f;
	m_mFRestitution = 0.0f;
	m_mFFriction = 0.25f;
	m_rayCollisionFlags = 1;
	m_shapeCollisionFlags = -1;
	m_keepFlowFlags = 0;
	m_collisionFlags = 0;
	m_bulletCollisionFilter = 0;
}

BoatViscositySetup::BoatViscositySetup()
{
	m_mFSlowSpeedMulUse = 1.0f;
	m_mFBuoyancyMul = 1.0f;
	m_mFWaterIntoDragMul = 1.0f;
	m_mFWaterIntoMaxDragSpeedMul = 1.0f;
}

BoatWaterTestSetup::BoatWaterTestSetup()
{
	m_mFWaveLength = 35.0f;
	m_mFMaxWaveHeight = 0.2f;
	m_mFMinWaveHeight = -0.05f;
	m_mFSlideAngleForNoWaves = 20.0f;
	m_mFSpeedForMaxEffect = 40.0f;
	m_mBEnabled = 1;
	m_viscosityFlags1 = 0;
	m_viscosityFlags2 = 0;
	m_viscosity[1].m_mFSlowSpeedMulUse = 0.9f;
	m_viscosity[1].m_mFBuoyancyMul = 1.2f;
	m_viscosity[1].m_mFWaterIntoDragMul = 1.2f;
	m_viscosity[1].m_mFWaterIntoMaxDragSpeedMul = 1.1f;
	m_viscosity[2].m_mFSlowSpeedMulUse = 0.8f;
	m_viscosity[2].m_mFBuoyancyMul = 1.4f;
	m_viscosity[2].m_mFWaterIntoDragMul = 1.4f;
	m_viscosity[2].m_mFWaterIntoMaxDragSpeedMul = 1.2f;
	m_viscosity[3].m_mFSlowSpeedMulUse = 0.7f;
	m_viscosity[3].m_mFBuoyancyMul = 1.6f;
	m_viscosity[3].m_mFWaterIntoDragMul = 1.6f;
	m_viscosity[3].m_mFWaterIntoMaxDragSpeedMul = 1.3f;
}

BoatNitroSetup::BoatNitroSetup()
{
	m_mBAllowNitro = 0;
	m_mFDragMul = 0.1f;
	m_mFPropForceMul = 1.0f;
	m_mFFallOffTime = 1.0f;
	m_mFAntiPitch = 0.9f;
}

BoatSetup::BoatSetup()
{
	m_outboardMotor.m_pControls = &m_controls;
	m_inAir.m_pControls = &m_controls;
}
