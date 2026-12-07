// The car physics setup saved to the XML (in-air, controls, weight transfer, general, aerodynamics and
// downforce, power slide, nitro and arcade drift); each function saves one group of tuning values
// with its range and step.
//
// Differs by design: these setup serialisers take the
// parent attribute in EAX and the flags in ESI (or the object in a stack slot) -- a link time
// calling convention that cannot be written in source -- so they are written as ordinary member
// functions of (parent, flags). The XML names, ranges and steps are from the code.
#include "SlMemory/Common/SlMemory.h"

#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"

#include "SlPhysics/Common/Car/SlCarSetup.h"

#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <stdio.h>
#include <xmmintrin.h>
#include "SlMaths/Common/SlMathsConstants.h"

void CarInAirSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "InAir", flags, 0);
	SlXML::AccessBool(group, "m_bOrientateUpWithSurface", &m_mBOrientateUpWithSurface, flags);
	SlXML::AccessBool(group, "m_bOrientateFwdWithVelocity", &m_mBOrientateFwdWithVelocity, flags);
	SlXML::AccessF32(group, "AirStabiliserBlendInTime", &m_airStabiliserBlendInTime, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "AirStabiliserSpeedMul", &m_airStabiliserSpeedMul, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "AirStabiliserMaxRotVelRadsSec", &m_airStabiliserMaxRotVelRadsSec, flags, 0.0f, kTwoPi, kDegreesToRadians);
	SlXML::AccessBool(group, "Allow_Damping", &m_allowDamping, flags);
	SlXML::AccessF32(group, "RollDampRatePs", &m_rollDampRatePs, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "YawDampRatePs", &m_yawDampRatePs, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "PitchDampRatePs", &m_pitchDampRatePs, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "m_bAllowAftertouch", &m_mBAllowAftertouch, flags);
	SlXML::AccessF32(group, "m_fAftertouchAccelRadsPSPS", &m_mFAftertouchAccelRadsPSPS, flags, 0.0f, kTwoPi, kDegreesToRadians);
	SlXML::AccessF32(group, "m_fAftertouchMaxRadsPS", &m_mFAftertouchMaxRadsPS, flags, 0.0f, kTwoPi, kDegreesToRadians);
	SlXML::AccessGap(group, "Barrel_Roll", flags);
	SlXML::AccessF32(group, "BarrelRollStrafeDist", &m_barrelRollStrafeDist, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollStrafeDistUp", &m_barrelRollStrafeDistUp, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "BarrelRollTime", &m_barrelRollTime, flags, 0.01f, 5.0f, 0.01f);
}

void CarControlSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Controls", flags, 0);
	SlXML::AccessCurve(group, "m_maxSteerAtSpeed", &m_maxSteerAtSpeed, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "m_analogGradientCurve", &m_analogGradientCurves[0], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_WiiClassic", &m_analogGradientCurves[1], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_WiiDRC", &m_analogGradientCurves[2], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_WiiRemote", &m_analogGradientCurves[3], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_WiiNunchuk", &m_analogGradientCurves[4], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_Vita", &m_analogGradientCurves[5], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "AnalogGradientCurve_3DS", &m_analogGradientCurves[6], flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessF32(group, "m_fCarTiltControlPower", &m_mFCarTiltControlPower, flags, 0.01f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fRestoreSteerSpeed", &m_mFRestoreSteerSpeed, flags, 0.01f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSteerSpeed", &m_mFSteerSpeed, flags, 0.01f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fPedalSpeed", &m_mFPedalSpeed, flags, 0.01f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fHandbrakeSpeed", &m_mFHandbrakeSpeed, flags, 0.01f, 1.0f, 0.01f);
}

void CarWeightTransferSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "WeightTransfer", flags, 0);
	SlXML::AccessF32(group, "m_fCalcWeightTranferY", &m_mFCalcWeightTranferY, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fCalcWeightTranferZ", &m_mFCalcWeightTranferZ, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxLongAccel", &m_mFMaxLongAccel, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "m_fMaxLatAccel", &m_mFMaxLatAccel, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSuspensionWeightTypeSmooth", &m_mFSuspensionWeightTypeSmooth, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "m_bWeightRearStabilise", &m_mBWeightRearStabilise, flags);
	SlXML::AccessU32(group, "m_uWeightTransferType", &m_mUWeightTransferType, flags, 0, 2);
}

void CarGeneralSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "General", flags, 0);
	SlXML::AccessF32(group, "m_fMass", &m_mFMass, flags, 10.0f, 4000.0f, 10.0f);
	SlXML::AccessVector(group, "m_vCenterOfMass", &m_mVCenterOfMass, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessVector(group, "m_vInertiaTensor", &m_mVInertiaTensor, flags, 0.1f, 10.0f, 0.1f);
	SlXML::AccessVector(group, "m_vCollisionMin", &m_mVCollisionMin, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(group, "m_vCollisionMax", &m_mVCollisionMax, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fRestitution", &m_mFRestitution, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fFriction", &m_mFFriction, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "m_bRollStabiliser", &m_mBRollStabiliser, flags);
	SlXML::AccessBool(group, "m_bAllowSuspensionHardCollision", &m_mBAllowSuspensionHardCollision, flags);
	SlXML::AccessBool(group, "m_bWheelForceStabiliser", &m_mBWheelForceStabiliser, flags);
	SlXML::AccessBool(group, "m_bAutoHandbrake", &m_mBAutoHandbrake, flags);
	SlXML::AccessBool(group, "m_bAllowSelfRight", &m_mBAllowSelfRight, flags);
	SlXML::AccessF32(group, "m_fMaxGravityAngleDegs", &m_mFMaxGravityAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fMaxSpeedForMaxGravityMPH", &m_mFMaxSpeedForMaxGravityMPH, flags, 0.0f, 150.0f, 1.0f);
}

void CarAerodynamicsDownforceSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags, const char* name)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 0);
	SlXML::AccessF32(group, "m_fSpeedForWeightMulMph", &m_mFSpeedForWeightMulMph, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "m_fWeightMulAtSpeed", &m_mFWeightMulAtSpeed, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "m_fAerodynamicCoeff", &m_mFAerodynamicCoeff, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "m_fForceZPos", &m_mFForceZPos, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fForceYPos", &m_mFForceYPos, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessBool(group, "m_bApplyForce", &m_mBApplyForce, flags);
}

void CarAerodynamicsSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Aeros", flags, 0);
	SlXML::AccessF32(group, "m_fTerminalVelocityMph", &m_mFTerminalVelocityMph, flags, 0.0f, 300.0f, 1.0f);
	SlXML::AccessF32(group, "m_fExtraAccelerationRate", &m_mFExtraAccelerationRate, flags, -100.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "m_fOverSpeedDrag", &m_mFOverSpeedDrag, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fOverSpeedDragPower", &m_mFOverSpeedDragPower, flags, 1.0f, 5.0f, 0.01f);
	m_frontDownforce.SerialiseSetup(group, flags, "FrontDownforce");
	m_rearDownforce.SerialiseSetup(group, flags, "RearDownforce");
}

void CarPowerSlideConfig::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "PowerSlide", flags, 0);
	SlXML::AccessBool(group, "m_bAllowPowerSlide", &m_mBAllowPowerSlide, flags);
	SlXML::AccessBool(group, "m_bAllowSlideBasedOnControls", &m_mBAllowSlideBasedOnControls, flags);
	SlXML::AccessF32(group, "m_fSlideStartBrakeAmount", &m_mFSlideStartBrakeAmount, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSlideStartSteerAmount", &m_mFSlideStartSteerAmount, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "m_bAllowSlideLateralSpeed", &m_mBAllowSlideLateralSpeed, flags);
	SlXML::AccessF32(group, "m_fSlideStartLateralSpeed", &m_mFSlideStartLateralSpeed, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSlideHoldMinLateralSpeed", &m_mFSlideHoldMinLateralSpeed, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fMinTimeToStartSlide", &m_mFMinTimeToStartSlide, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpeedMinForDrifting", &m_mFSpeedMinForDrifting, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fOppSteerTorqueAtMaxAngle", &m_mFOppSteerTorqueAtMaxAngle, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "m_fOppSteerMaxAngle", &m_mFOppSteerMaxAngle, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fOppSteerTorqueAtMaxAngleBraking", &m_mFOppSteerTorqueAtMaxAngleBraking, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "m_fOppSteerMaxAngleBraking", &m_mFOppSteerMaxAngleBraking, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSteerTorque", &m_mFSteerTorque, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "m_fSteerMaxAngle", &m_mFSteerMaxAngle, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSteerTorqueBraking", &m_mFSteerTorqueBraking, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "m_fSteerMaxAngleBraking", &m_mFSteerMaxAngleBraking, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSelfRestoreTorque", &m_mFSelfRestoreTorque, flags, -5.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "m_fSelfRestoreMaxAngle", &m_mFSelfRestoreMaxAngle, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fSideDampingAccel", &m_mFSideDampingAccel, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSideDampingNoAccel", &m_mFSideDampingNoAccel, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpeedMaintainScale", &m_mFSpeedMaintainScale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSpeedMaintainScaleNoAccel", &m_mFSpeedMaintainScaleNoAccel, flags, 0.0f, 1.0f, 0.01f);
}

void CarNitroConfig::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Nitro", flags, 0);
	SlXML::AccessBool(group, "m_bAllowNitro", &m_mBAllowNitro, flags);
	SlXML::AccessF32(group, "m_fTorqueMul", &m_mFTorqueMul, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fExtraDragMul", &m_mFExtraDragMul, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fAntiPitch", &m_mFAntiPitch, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fFallOffTime", &m_mFFallOffTime, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fLongitudinalGripMultiple", &m_mFLongitudinalGripMultiple, flags, 0.0f, 10.0f, 0.1f);
}

void CarArcadeDriftConfig::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "ArcadeDrift", flags, 0);
	SlXML::AccessBool(group, "m_bAllowDrift", &m_mBAllowDrift, flags);
	SlXML::AccessGap(group, "EnterAndExit", flags);
	SlXML::AccessF32(group, "m_fSpeedMinForDrifting", &m_mFSpeedMinForDrifting, flags, 0.0f, 120.0f, 1.0f);
	SlXML::AccessBool(group, "m_bAllowStartMidAir", &m_mBAllowStartMidAir, flags);
	SlXML::AccessF32(group, "EnterTime", &m_enterTime, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "ExitAngle", &m_exitAngle, flags, 0.0f, 20.0f, 0.5f);
	SlXML::AccessF32(group, "ExtraBrakingMul", &m_extraBrakingMul, flags, 1.0f, 10.0f, 0.1f);
	SlXML::AccessGap(group, "VisualAngle", flags);
	SlXML::AccessF32(group, "DriftAngleMin", &m_driftAngleMin, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "DriftAngleDefault", &m_driftAngleDefault, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fDriftAngleMax", &m_fDriftAngleMax, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group, "SpringRates", flags);
	SlXML::AccessF32(group, "m_fEnterSpring", &m_mFEnterSpring, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fEnterDampening", &m_mFEnterDampening, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fDefaultSpring", &m_mFDefaultSpring, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fDefaultDampening", &m_mFDefaultDampening, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fExitSpring", &m_mFExitSpring, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fExitDampening", &m_mFExitDampening, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "ActualTurnRates", flags);
	SlXML::AccessF32(group, "TurnRate_Enter_Power", &m_turnRateEnterPower, flags, 1.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "TurnRate_Default_Power", &m_turnRateDefaultPower, flags, 1.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "TurnRate_Default_Min", &m_turnRateDefaultMin, flags, -360.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "TurnRate_Default_Max", &m_turnRateDefaultMax, flags, -360.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "TurnRate_Exit_Min", &m_turnRateExitMin, flags, -360.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "TurnRate_Exit_Max", &m_turnRateExitMax, flags, -360.0f, 360.0f, 1.0f);
	SlXML::AccessF32(group, "TurnRate_Extra_No_Throttle", &m_turnRateExtraNoThrottle, flags, 0.0f, 360.0f, 1.0f);
	m_stickRate.SerialiseSetup(group, flags);
	m_extraRate.SerialiseSetup(group, flags);
}

extern const char* g_CarTyreSetup_tyreNames[2] = { "FrontTyreSetup", "RearTyreSetup" }; // 0x00BC33DC  "FrontTyreSetup", "RearTyreSetup"
extern const char* g_CarWheelSetup_wheelNames[4] = { "FLWheel", "FRWheel", "RLWheel", "RRWheel" };         // 0x00BC33E4  "FLWheel", ...
extern const char* g_CarWheelSetup_suspensionNames[4] = { "FLSusp", "FRSusp", "RLSusp", "RRSusp" }; // 0x00BC33F4  "FLSusp", ...

// One tyre's friction model (the PC body takes the tyre index in EAX and the object on the stack).
void CarTyreSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags, unsigned int tyre)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, g_CarTyreSetup_tyreNames[tyre], flags, 0);
	SlXML::AccessCurve(group, "m_slipAngleCurve", &m_slipAngleCurve, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "m_slipRatioCurve", &m_slipRatioCurve, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessU32(group, "m_uTyreFrictionType", &m_mUTyreFrictionType, flags, 0, 2);
	SlXML::AccessU32(group, "m_uTyreCurveType", &m_mUTyreCurveType, flags, 0, 0);
	SlXML::AccessF32(group, "m_fSemiEmpericalPeakSlipRatio", &m_mFSemiEmpericalPeakSlipRatio, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fSemiEmpericalPeakSlipAngleDegs", &m_mFSemiEmpericalPeakSlipAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fBrushPeakSlipRatio", &m_mFBrushPeakSlipRatio, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fBrushPeakSlipAngleDegs", &m_mFBrushPeakSlipAngleDegs, flags, 0.0f, 90.0f, 1.0f);
}

// One wheel and its suspension, each in a group named by the wheel (FL, FR, RL, RR).
void CarWheelSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags, unsigned int wheel)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, g_CarWheelSetup_wheelNames[wheel], flags, 0);
	SlXML::AccessF32(group, "m_fMaxSteerAngle", &m_mFMaxSteerAngle, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "m_fFwdFrictionMul", &m_mFFwdFrictionMul, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fFwdFrictionMulBrake", &m_mFFwdFrictionMulBrake, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fSideFrictionMul", &m_mFSideFrictionMul, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fSideFrictionMulReverse", &m_mFSideFrictionMulReverse, flags, 0.0f, 10.0f, 0.05f);
	SlXML::AccessF32(group, "m_fWheelRadiusLogic", &m_mFWheelRadiusLogic, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fWheelRadiusGraphical", &m_mFWheelRadiusGraphical, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fWheelInertia", &m_mFWheelInertia, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "m_fWheelWidth", &m_mFWheelWidth, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fBrakeTorque", &m_mFBrakeTorque, flags, 0.0f, 100000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fHandbrakeTorque", &m_mFHandbrakeTorque, flags, 0.0f, 100000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fRollingResistanceForce", &m_mFRollingResistanceForce, flags, 0.0f, 10000.0f, 0.1f);
	SlXML::AccessF32(group, "m_fCamber", &m_mFCamber, flags, -kQuarterPi, kQuarterPi, 0.0017453292f);
	SlXML::AccessF32(group, "m_fToe", &m_mFToe, flags, -kQuarterPi, kQuarterPi, 0.0017453292f);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(parent, g_CarWheelSetup_suspensionNames[wheel], flags, 0);
	SlXML::AccessF32(group2, "m_fMaxLength", &m_suspension.m_mFMaxLength, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "m_fExtraGraphicalMoveInY", &m_suspension.m_mFExtraGraphicalMoveInY, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "m_fSpringStrengthAtMax", &m_suspension.m_mFSpringStrengthAtMax, flags, 0.0f, 30000.0f, 100.0f);
	SlXML::AccessF32(group2, "m_fSpringStrengthAtMin", &m_suspension.m_mFSpringStrengthAtMin, flags, 0.0f, 30000.0f, 100.0f);
	SlXML::AccessF32(group2, "m_fSpringDamping", &m_suspension.m_mFSpringDamping, flags, 0.0f, 30000.0f, 100.0f);
	SlXML::AccessVector(group2, "m_vHardPoint", &m_suspension.m_mVHardPoint, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group2, "m_fAntiRoll", &m_suspension.m_mFAntiRoll, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "m_fAntiPitch", &m_suspension.m_mFAntiPitch, flags, 0.0f, 1.0f, 0.01f);
}

CarWheelSetup& CarWheelSetup::operator=(const CarWheelSetup& other)
{
	m_mFMaxSteerAngle = other.m_mFMaxSteerAngle;
	m_mFFwdFrictionMul = other.m_mFFwdFrictionMul;
	m_mFFwdFrictionMulBrake = other.m_mFFwdFrictionMulBrake;
	m_mFSideFrictionMul = other.m_mFSideFrictionMul;
	m_mFSideFrictionMulReverse = other.m_mFSideFrictionMulReverse;
	m_mFWheelRadiusLogic = other.m_mFWheelRadiusLogic;
	m_mFWheelRadiusGraphical = other.m_mFWheelRadiusGraphical;
	m_mFWheelInertia = other.m_mFWheelInertia;
	m_mFWheelWidth = other.m_mFWheelWidth;
	m_mFBrakeTorque = other.m_mFBrakeTorque;
	m_mFHandbrakeTorque = other.m_mFHandbrakeTorque;
	m_mFRollingResistanceForce = other.m_mFRollingResistanceForce;
	m_mFCamber = other.m_mFCamber;
	m_mFToe = other.m_mFToe;
	m_skidAngleStart = other.m_skidAngleStart;
	m_skidAngleFull = other.m_skidAngleFull;
	m_surfacePhaseRate = other.m_surfacePhaseRate;
	m_suspension.m_mFMaxLength = other.m_suspension.m_mFMaxLength;
	m_suspension.m_mFExtraGraphicalMoveInY = other.m_suspension.m_mFExtraGraphicalMoveInY;
	m_suspension.m_mFSpringStrengthAtMax = other.m_suspension.m_mFSpringStrengthAtMax;
	m_suspension.m_mFSpringStrengthAtMin = other.m_suspension.m_mFSpringStrengthAtMin;
	m_suspension.m_mFSpringDamping = other.m_suspension.m_mFSpringDamping;
	m_suspension.m_mVHardPoint = other.m_suspension.m_mVHardPoint;
	m_suspension.m_mFAntiRoll = other.m_suspension.m_mFAntiRoll;
	m_suspension.m_mFAntiPitch = other.m_suspension.m_mFAntiPitch;
	m_suspension.m_groundMaterials = other.m_suspension.m_groundMaterials;
	return *this;
}

// The whole car setup: the two tyres, the front left and rear left wheels (the right wheels are
// their copies with the hard point mirrored in x), then the driveline, controls, general,
// aerodynamics, power slide, nitro, arcade drift, weight transfer and in-air groups.
void CarSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	m_tyres[0].SerialiseSetup(parent, flags, 0);
	m_tyres[1].SerialiseSetup(parent, flags, 1);
	CarWheelSetup* const frontLeft = &m_wheels[0];
	CarWheelSetup* const rearLeft = &m_wheels[2];
	frontLeft->SerialiseSetup(parent, flags, 0);
	rearLeft->SerialiseSetup(parent, flags, 2);
	m_wheels[1] = *frontLeft;
	m_wheels[3] = *rearLeft;
	// the right wheels mirror the left ones' hard points
	m_wheels[1].m_suspension.m_mVHardPoint.X() = -m_wheels[1].m_suspension.m_mVHardPoint.X();
	m_wheels[3].m_suspension.m_mVHardPoint.X() = -m_wheels[3].m_suspension.m_mVHardPoint.X();
	m_driveline.SerialiseSetup(parent, flags);
	m_control.SerialiseSetup(parent, flags);
	m_general.SerialiseSetup(parent, flags);
	m_aerodynamics.SerialiseSetup(parent, flags);
	m_powerSlide.SerialiseSetup(parent, flags);
	m_nitro.SerialiseSetup(parent, flags);
	m_arcadeDrift.SerialiseSetup(parent, flags);
	m_weightTransfer.SerialiseSetup(parent, flags);
	m_inAir.SerialiseSetup(parent, flags);
}

// The driveline: drive split and differentials, the gears (ratio 0 is reverse, so negative) and
// their inertias, then clutch, shift points, engine and the torque curve. The "GearInertias" and
// "Other" gaps are SlXML::AccessGap calls.
void CarDrivelineSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "DriveLine", flags, 0);
	SlXML::AccessGap(group, "Drive", flags);
	SlXML::AccessF32(group, "m_fDriveRatioFront", &m_mFDriveRatioFront, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fDiffLockingCoeffFront", &m_mFDiffLockingCoeffFront, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "m_fDiffLockingCoeffRear", &m_mFDiffLockingCoeffRear, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "m_f4WDDiffLockingCoeff", &m_mF4WDDiffLockingCoeff, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "m_fDiffInertia", &m_mFDiffInertia, flags, 0.001f, 0.5f, 0.001f);
	SlXML::AccessGap(group, "Gears", flags);
	SlXML::AccessU32(group, "m_uNumGears", &m_mUNumGears, flags, 1, 7);
	SlXML::AccessF32(group, "m_fFinalDriveRatio", &m_mFFinalDriveRatio, flags, 0.0f, 10.0f, 0.1f);
	char name[128];
	for (unsigned int i = 0; i < 8; ++i)
	{
		sprintf_s(name, sizeof(name), "m_fGearRatios%i", i);
		if (i == 0)
		{
			SlXML::AccessF32(group, name, &m_mFGearRatios[0], flags, -10.0f, -0.01f, 0.01f);
		}
		else
		{
			SlXML::AccessF32(group, name, &m_mFGearRatios[i], flags, 0.01f, 5.0f, 0.01f);
		}
	}
	SlXML::AccessGap(group, "GearInertias", flags);
	for (unsigned int i = 0; i < 8; ++i)
	{
		sprintf_s(name, sizeof(name), "m_fGearInertias%i", i);
		SlXML::AccessF32(group, name, &m_mFGearInertias[i], flags, 0.0001f, 0.01f, 0.0001f);
	}
	SlXML::AccessGap(group, "Other", flags);
	SlXML::AccessF32(group, "m_fReverseClutchTimer", &m_mFReverseClutchTimer, flags, 0.001f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "m_fClutchTimer", &m_mFClutchTimer, flags, 0.001f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "m_fShiftUpRPM", &m_mFShiftUpRPM, flags, 0.0f, 20000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fShiftDownRPM", &m_mFShiftDownRPM, flags, 0.0f, 20000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fEngineInertia", &m_mFEngineInertia, flags, 0.01f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fEngineBrakingCoeff", &m_mFEngineBrakingCoeff, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "m_fEngineIdleRPM", &m_mFEngineIdleRPM, flags, 0.0f, 20000.0f, 100.0f);
	SlXML::AccessF32(group, "m_fEngineAutoClutchRPM", &m_mFEngineAutoClutchRPM, flags, 0.0f, 20000.0f, 100.0f);
	SlXML::AccessCurve(group, "m_torqueCurve", &m_torqueCurve, flags, 0.0f, 6000.0f, 1.0f);
}
