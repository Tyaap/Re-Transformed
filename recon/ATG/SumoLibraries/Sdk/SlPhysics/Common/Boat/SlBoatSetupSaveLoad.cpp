// The boat physics setup saved to the XML (drift, nitro, outboard motor, in-air, controls, buoyancy,
// poke, general, water test, viscosity and the top level boat setup); each function saves one group
// of tuning values with its range and step.
//
// Differs by design: these setup serialisers take the
// parent attribute in EAX and the flags in ESI (or the object in a stack slot) -- a link time
// calling convention that cannot be written in source -- so they are written as ordinary member
// functions of (parent, flags). The XML names, ranges and steps are from the code.
#include "SlMemory/Common/SlMemory.h"
#include "BoatBuoyancySetup.h"
#include "BoatControlsSetup.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"

#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"

#include "BoatSetup.h"

#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

#include "SlPhysics/Common/SlXML.h"
#include <stdio.h>

class SlXMLAttribute;

void BoatDriftSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Drift", flags, 1);
	SlXML::AccessBool(group, "m_bAllowDrifting", &m_mBAllowDrifting, flags);
	SlXML::AccessGap(group, "Other", flags);
	SlXML::AccessBool(group, "m_bAllowStartMidAir", &m_mBAllowStartMidAir, flags);
	SlXML::AccessF32(group, "m_fInAirControl", &m_mFInAirControl, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMinSpeedForDriftMph", &m_mFMinSpeedForDriftMph, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessGap(group, "VisualAngle", flags);
	SlXML::AccessF32(group, "m_fMinAngleDegs", &m_mFMinAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fMaxAngleDegs", &m_mFMaxAngleDegs, flags, 0.0f, 90.0f, 1.1f);
	SlXML::AccessF32(group, "m_fExitAngleDegs", &m_mFExitAngleDegs, flags, 0.0f, 90.0f, 1.1f);
	SlXML::AccessF32(group, "m_fSpringStrengthDefault", &m_mFSpringStrengthDefault, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpringDampeningDefault", &m_mFSpringDampeningDefault, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpringStrengthEnter", &m_mFSpringStrengthEnter, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpringDampeningEnter", &m_mFSpringDampeningEnter, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpringStrengthExit", &m_mFSpringStrengthExit, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpringDampeningExit", &m_mFSpringDampeningExit, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "RotationAngle", flags);
	SlXML::AccessF32(group, "m_fRotationMaxAngleDegsPs", &m_mFRotationMaxAngleDegsPs, flags, 0.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "m_fRotationMinAngleDegsPs", &m_mFRotationMinAngleDegsPs, flags, 0.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "m_fRotationAnglePower", &m_mFRotationAnglePower, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fRotationNoThrottleExtraAngleDegsPs", &m_mFRotationNoThrottleExtraAngleDegsPs, flags, 0.0f, 360.0f, 1.0f);
	SlXML::AccessGap(group, "Enter", flags);
	SlXML::AccessF32(group, "m_fEnterPower", &m_mFEnterPower, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "m_fEnterTimer", &m_mFEnterTimer, flags, 0.0f, 1.0f, 0.01f);
	m_stickRate.SerialiseSetup(group, flags);
	m_extraRate.SerialiseSetup(group, flags);
}

void BoatNitroSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Nitro", flags, 1);
	SlXML::AccessBool(group, "m_bAllowNitro", &m_mBAllowNitro, flags);
	SlXML::AccessF32(group, "m_fPropForceMul", &m_mFPropForceMul, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fDragMul", &m_mFDragMul, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "m_fFallOffTime", &m_mFFallOffTime, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "m_fAntiPitch", &m_mFAntiPitch, flags, 0.0f, 1.0f, 0.01f);
}

void BoatOutboardMotorSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "OutboardMotor", flags, 1);
	SlXML::AccessGap(group, "Engine", flags);
	SlXML::AccessF32(group, "m_fEngineInertia", &m_mFEngineInertia, flags, 0.0f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "m_fEngineGearRatio", &m_mFEngineGearRatio, flags, 0.0f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "m_fEngineIdleRPM", &m_mFEngineIdleRPM, flags, 0.0f, 10000.0f, 10.0f);
	SlXML::AccessF32(group, "m_fEngineMaxRPM", &m_mFEngineMaxRPM, flags, 0.0f, 10000.0f, 10.0f);
	SlXML::AccessF32(group, "m_fEngineMinRPM", &m_mFEngineMinRPM, flags, 0.0f, 10000.0f, 10.0f);
	SlXML::AccessF32(group, "m_fEngineTorque", &m_mFEngineTorque, flags, 0.0f, 2500.0f, 10.0f);
	SlXML::AccessF32(group, "m_fEngineAutoClutchRPM", &m_mFEngineAutoClutchRPM, flags, 0.0f, 10000.0f, 10.0f);
	SlXML::AccessF32(group, "m_fEngineBrakeCoeff", &m_mFEngineBrakeCoeff, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessGap(group, "Prop", flags);
	SlXML::AccessF32(group, "m_fTopSpeed", &m_mFTopSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "m_fPropDragMul", &m_mFPropDragMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessCurve(group, "m_cPropSlipCurve-Prop_Slip-Propulsion_Coeff", &m_mCPropSlipCurve, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessGap(group, "Tiller", flags);
	SlXML::AccessF32(group, "m_fRudderDragConstant", &m_mFRudderDragConstant, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fRudderDragMaxSideSpeed", &m_mFRudderDragMaxSideSpeed, flags, 0.0f, 40.0f, 0.5f);
	SlXML::AccessGap(group, "Position", flags);
	SlXML::AccessVector(group, "m_vForcePosition", &m_mVForcePosition, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxSteerAngleDegs", &m_mFMaxSteerAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group, "Braking", flags);
	SlXML::AccessF32(group, "m_fBrakeForce", &m_mFBrakeForce, flags, 0.0f, 30000.0f, 100.0f);
	SlXML::AccessGap(group, "Reversing", flags);
	SlXML::AccessF32(group, "m_fReverseMaxSpeedMPH", &m_mFReverseMaxSpeedMPH, flags, 0.0f, 50.0f, 1.0f);
	SlXML::AccessF32(group, "m_fReverseForce", &m_mFReverseForce, flags, 0.0f, 30000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fReverseSteerForce", &m_mFReverseSteerForce, flags, 0.0f, 5000.0f, 100.0f);
	SlXML::AccessGap(group, "Stability", flags);
	SlXML::AccessF32(group, "m_fAntiRoll", &m_mFAntiRoll, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fAntiPitch", &m_mFAntiPitch, flags, 0.0f, 1.0f, 0.01f);
}

void BoatInAirSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "InAir", flags, 1);
	SlXML::AccessF32(group, "m_fDampAccelRate", &m_mFDampAccelRate, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessGap(group, "Air_Yaw_Stabilise", flags);
	SlXML::AccessF32(group, "m_fYawAngAccelRate", &m_mFYawAngAccelRate, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fYawMaxAngVel", &m_mFYawMaxAngVel, flags, 0.0f, 6.0f, 0.05f);
	SlXML::AccessGap(group, "Air_Roll_Stabilise", flags);
	SlXML::AccessBool(group, "m_bRightRollToUp", &m_mBRightRollToUp, flags);
	SlXML::AccessF32(group, "m_fRollMinAngVelForBarrelRoll", &m_mFRollMinAngVelForBarrelRoll, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fRollMaxAngVel", &m_mFRollMaxAngVel, flags, 0.0f, 6.0f, 0.05f);
	SlXML::AccessGap(group, "Air_Pitch_Stabilise", flags);
	SlXML::AccessF32(group, "m_fPitchAngAccelRate", &m_mFPitchAngAccelRate, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fPitchMaxAngVel", &m_mFPitchMaxAngVel, flags, 0.0f, 6.0f, 0.05f);
	SlXML::AccessF32(group, "PitchMaxAngleDegs", &m_pitchMaxAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "PitchMinAngleDegs", &m_pitchMinAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "PitchDefaultDegs", &m_pitchDefaultDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group, "Aftertouch", flags);
	SlXML::AccessF32(group, "m_fAfterTouchVelMul", &m_mFAfterTouchVelMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessGap(group, "Aerodynamics", flags);
	SlXML::AccessF32(group, "m_fDragCoeff", &m_mFDragCoeff, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fAirDownForceCoeffUpwards", &m_mFAirDownForceCoeffUpwards, flags, 0.0f, 30.0f, 0.05f);
	SlXML::AccessF32(group, "m_fHeightForUpwardsMin", &m_mFHeightForUpwardsMin, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fHeightForUpwardsMax", &m_mFHeightForUpwardsMax, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fAirDownForceCoeffDown", &m_mFAirDownForceCoeffDown, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fAirDownForceMaxSpeed", &m_mFAirDownForceMaxSpeed, flags, 0.0f, 2000.0f, 1.0f);
}

void BoatControlsSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Controls", flags, 1);
	SlXML::AccessGap(group, "Input", flags);
	SlXML::AccessF32(group, "m_fRestoreSteerSpeed", &m_mFRestoreSteerSpeed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSteerSpeed", &m_mFSteerSpeed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fThrottleSpeed", &m_mFThrottleSpeed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fNitroSpeed", &m_mFNitroSpeed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "Steer_Reduction", flags);
	SlXML::AccessF32(group, "m_fControlMapPower", &m_controlMapPower[0], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_WiiClassic", &m_controlMapPower[1], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_WiiDRC", &m_controlMapPower[2], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_WiiRemote", &m_controlMapPower[3], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_WiiNunchuk", &m_controlMapPower[3], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_Vita", &m_controlMapPower[5], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "ControlMapPower_3DS", &m_controlMapPower[6], flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessCurve(group, "m_steerReduce-Speed_MPH-Steer_Multiple", &m_steerReduce, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "TiltPower", flags);
	SlXML::AccessF32(group, "m_fTiltControlPower", &m_mFTiltControlPower, flags, 1.0f, 3.0f, 0.1f);
	SlXML::AccessGap(group, "SideSlideForwardSpeedPreserve", flags);
	SlXML::AccessF32(group, "m_fMaxSpeedPreserveMPH", &m_mFMaxSpeedPreserveMPH, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessCurve(group, "m_forwardPreseve-SlideAngle_DEG-Forward_Force_Preserve", &m_forwardPreseve, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "TurnAngle", flags);
	SlXML::AccessF32(group, "m_fMaxTurnAngleNoThrottleMul", &m_mFMaxTurnAngleNoThrottleMul, flags, 1.0f, 3.0f, 0.01f);
	SlXML::AccessCurve(group, "MaxTurnAngle-Speed_MPH-Angle_Degs", &m_maxTurnAngle, flags, 0.0f, 10.0f, 0.01f);
}

void BoatBuoyancySetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Buoyancy", flags, 1);
	SlXML::AccessGap(group, "Buoyancy_Volume", flags);
	SlXML::AccessVector(group, "m_vBuoyancyShapeMin", &m_mVBuoyancyShapeMin, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessVector(group, "m_vBuoyancyShapeMax", &m_mVBuoyancyShapeMax, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "Fluid_Dynamics", flags);
	SlXML::AccessF32(group, "m_fBuoyancyDragInCorner", &m_mFBuoyancyDragInCorner, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxDragSpeedIntoWaterCorner", &m_mFMaxDragSpeedIntoWaterCorner, flags, 0.0f, 40.0f, 0.5f);
	SlXML::AccessF32(group, "m_fBuoyancyDragOutCOM", &m_mFBuoyancyDragOutCOM, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxDragSpeedOutOfWaterCOM", &m_mFMaxDragSpeedOutOfWaterCOM, flags, 0.0f, 40.0f, 0.5f);
	SlXML::AccessF32(group, "m_fRotationalDragMaxSpeed", &m_mFRotationalDragMaxSpeed, flags, 0.0f, 6.0f, 0.1f);
	SlXML::AccessF32(group, "m_fRotationalDragConstant", &m_mFRotationalDragConstant, flags, 0.0f, 40.0f, 0.1f);
	SlXML::AccessF32(group, "m_fRotationalAngleMaxDrag", &m_mFRotationalAngleMaxDrag, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessBool(group, "m_bNeverApplyBelowCOM", &m_mBNeverApplyBelowCOM, flags);
	SlXML::AccessF32(group, "m_fDragPower", &m_mFDragPower, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fLongitudinalDrag", &m_mFLongitudinalDrag, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "m_fLateralDragMaxSideSpeed", &m_mFLateralDragMaxSideSpeed, flags, 0.0f, 40.0f, 0.5f);
	SlXML::AccessF32(group, "m_fLateralDragMaxSideSpeedCOM", &m_mFLateralDragMaxSideSpeedCOM, flags, 0.0f, 40.0f, 0.5f);
	SlXML::AccessCurve(group, "m_cLateralDragCoeff-Ratio_Submerged-Drag_Coefficient", &m_mCLateralDragCoeff, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "Buoyancy_Mul", flags);
	SlXML::AccessF32(group, "m_fSlowSpeedBuoyancyMul", &m_mFSlowSpeedBuoyancyMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpeedForSlowBuoyancyMph", &m_mFSpeedForSlowBuoyancyMph, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessCurve(group, "m_cBuoyancyMul-Ratio_Submerged-Buoyancy_Multiplier", &m_mCBuoyancyMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "Landing_Attributes", flags);
	SlXML::AccessF32(group, "m_fTimeInAirForZeroDrag", &m_mFTimeInAirForZeroDrag, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "m_fTimeAfterLandingForZeroDrag", &m_mFTimeAfterLandingForZeroDrag, flags, 0.0f, 3.0f, 0.1f);
	SlXML::AccessF32(group, "m_fMaxDepthBeforeDragReset", &m_mFMaxDepthBeforeDragReset, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessGap(group, "Stability", flags);
	SlXML::AccessF32(group, "m_fAntiRoll", &m_mFAntiRoll, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fAntiPitch", &m_mFAntiPitch, flags, 0.0f, 1.0f, 0.01f);
}

void BoatGeneralSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "General", flags, 1);
	SlXML::AccessGap(group, "Collision", flags);
	SlXML::AccessVector(group, "m_vCollisionMin", &m_mVCollisionMin, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessVector(group, "m_vCollisionMax", &m_mVCollisionMax, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "Mass", flags);
	SlXML::AccessF32(group, "m_fMass", &m_mFMass, flags, 0.0f, 1000.0f, 1.0f);
	SlXML::AccessVector(group, "m_vCenterOfMass", &m_mVCenterOfMass, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessVector(group, "m_vInertiaTensor", &m_mVInertiaTensor, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "Barrel_Roll", flags);
	SlXML::AccessF32(group, "BarrelRollStrafeDist", &m_barrelRollStrafeDist, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollStrafeDistUp", &m_barrelRollStrafeDistUp, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollTime", &m_barrelRollTime, flags, 0.01f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "Extra_Roll", flags);
	SlXML::AccessF32(group, "ExtraRollFromSlideDegs", &m_extraRollFromSlideDegs, flags, 0.0f, 90.0f, 0.5f);
	SlXML::AccessF32(group, "ExtraRollFromSlideDegsDrifting", &m_extraRollFromSlideDegsDrifting, flags, 0.0f, 90.0f, 0.5f);
	SlXML::AccessF32(group, "m_fExtraRollSpringStiffness", &m_mFExtraRollSpringStiffness, flags, 0.0f, 90.0f, 0.1f);
	SlXML::AccessF32(group, "m_fExtraRollSpringDamping", &m_mFExtraRollSpringDamping, flags, 0.0f, 90.0f, 0.1f);
	SlXML::AccessF32(group, "ExtraRollMaxSpeedMph", &m_extraRollMaxSpeedMph, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessGap(group, "Physical_Properties", flags);
	SlXML::AccessF32(group, "m_fRestitution", &m_mFRestitution, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fFriction", &m_mFFriction, flags, 0.0f, 1.0f, 0.01f);
}

void BoatViscositySetup::SerialiseSetup(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	SlXML::AccessGap(group, "Viscosity_Setup", flags);
	SlXML::AccessF32(group, "m_fSlowSpeedMulUse", &m_mFSlowSpeedMulUse, flags, 0.1f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fWaterIntoDragMul", &m_mFWaterIntoDragMul, flags, 0.1f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fWaterIntoMaxDragSpeedMul", &m_mFWaterIntoMaxDragSpeedMul, flags, 0.1f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fBuoyancyMul", &m_mFBuoyancyMul, flags, 0.1f, 5.0f, 0.01f);
}

// The motor poke and three hull pokes (each opened by an inlined AccessGap "Hull_Poke_<n>").
void BoatPokeSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Poke", flags, 1);
	SlXML::AccessGap(group, "Motor_Poke", flags);
	SlXML::AccessF32(group, "m_fMotorRadius", &m_mFMotorRadius, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMotorSlipScale", &m_mFMotorSlipScale, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMotorMax", &m_mFMotorMax, flags, 0.0f, 10.0f, 0.01f);
	for (unsigned int i = 0; i < 3; ++i)
	{
		char name[256];
		HullPoke& hull = m_hulls[i];
		sprintf_s(name, sizeof(name), "Hull_Poke_%d", i);
		SlXML::AccessGap(group, name, flags);
		sprintf_s(name, sizeof(name), "Rear_Displacement_%d", i);
		SlXML::AccessF32(group, name, &hull.m_rearDisplacement, flags, -5.0f, 5.0f, 0.01f);
		sprintf_s(name, sizeof(name), "Side_Displacement_%d", i);
		SlXML::AccessF32(group, name, &hull.m_sideDisplacement, flags, 0.0f, 20.0f, 0.01f);
		sprintf_s(name, sizeof(name), "Min_Speed_%d", i);
		SlXML::AccessF32(group, name, &hull.m_minSpeed, flags, 0.0f, 50.0f, 0.01f);
		sprintf_s(name, sizeof(name), "Max_Speed_%d", i);
		SlXML::AccessF32(group, name, &hull.m_maxSpeed, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(name, sizeof(name), "Max_Amount_%d", i);
		SlXML::AccessF32(group, name, &hull.m_maxAmount, flags, -50.0f, 50.0f, 0.01f);
		sprintf_s(name, sizeof(name), "Max_Radius_%d", i);
		SlXML::AccessF32(group, name, &hull.m_maxRadius, flags, 0.0f, 50.0f, 0.01f);
	}
}

// The water simulation: small waves, then four viscosity levels.
void BoatWaterTestSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "WaterSim", flags, 1);
	SlXML::AccessGap(group, "SmallWaves", flags);
	SlXML::AccessBool(group, "m_bEnabled", &m_mBEnabled, flags);
	SlXML::AccessF32(group, "m_fWaveLength", &m_mFWaveLength, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "m_fMinWaveHeight", &m_mFMinWaveHeight, flags, -0.5f, 0.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxWaveHeight", &m_mFMaxWaveHeight, flags, 0.0f, 0.5f, 0.01f);
	SlXML::AccessF32(group, "m_fSlideAngleForNoWaves", &m_mFSlideAngleForNoWaves, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSpeedForMaxEffect", &m_mFSpeedForMaxEffect, flags, 0.0f, 120.0f, 1.0f);
	const char* const levels[4] = { "Viscosity_Level0", "Viscosity_Level1", "Viscosity_Level2", "Viscosity_Level3" };
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_viscosity[i].SerialiseSetup(group, levels[i], flags);
	}
}

void BoatSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	m_controls.SerialiseSetup(parent, flags);
	m_general.SerialiseSetup(parent, flags);
	m_buoyancy.SerialiseSetup(parent, flags);
	m_outboardMotor.SerialiseSetup(parent, flags);
	m_inAir.SerialiseSetup(parent, flags);
	m_nitro.SerialiseSetup(parent, flags);
	m_drift.SerialiseSetup(parent, flags);
	m_poke.SerialiseSetup(parent, flags);
	m_waterTest.SerialiseSetup(parent, flags);
}
