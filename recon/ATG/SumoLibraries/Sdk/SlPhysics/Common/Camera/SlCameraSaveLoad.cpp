// The camera component definitions saved to the XML (euler, boost, accel, impact, fov, shake, target slide, rubber neck, collision and track side camera components, chase params); each function saves one component's tuning
// Differs by design: these setup serialisers are written as ordinary member functions of (parent,
// flags). The member offsets are read raw (At); the XML names, ranges and steps are from the code.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"

#include "SlPhysics/Common/SlXML.h"
#include <new>
#include <stdio.h>
#include "SlCameraChase.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"

class SlXMLAttribute;

void SlCameraComponentEulerDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "EulerDef", flags, 0);
	SlXML::AccessGap(group, "QuaterionSlerp", flags);
	SlXML::AccessF32(group, "fYawFrameLerpAmount", &m_fYawFrameLerpAmount, flags, 0.0f, 1.0f, 0.005f);
	SlXML::AccessF32(group, "fPitchFrameLerpAmount", &m_fPitchFrameLerpAmount, flags, 0.0f, 1.0f, 0.005f);
	SlXML::AccessGap(group, "LookVelBlend", flags);
	SlXML::AccessF32(group, "fVelocityBlendDrift", &m_fVelocityBlendDrift, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fVelocityBlend", &m_fVelocityBlend, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fVelocityBlendLowSpeed", &m_fVelocityBlendLowSpeed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fVelForNormalBlendMPH", &m_fVelForNormalBlendMPH, flags, 0.0f, 150.0f, 1.0f);
	SlXML::AccessGap(group, "ExtraRoll", flags);
	SlXML::AccessF32(group, "fRollFwdSpeedForMaxRoll", &m_fRollFwdSpeedForMaxRoll, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fRollAngleFromSteering", &m_fRollAngleFromSteering, flags, -45.0f, 45.0f, 0.5f);
	SlXML::AccessF32(group, "fRollFraction", &m_fRollFraction, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fRollRadsSec", &m_fRollRadsSec, flags, 0.0f, 20.0f, 0.1f);
}

void SlCameraComponentBoostDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "BoostDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fSpringStrRestore", &m_fSpringStrRestore, flags, 0.0f, 200.0f, 0.1f);
	SlXML::AccessF32(group, "fSpringDampRestore", &m_fSpringDampRestore, flags, 0.0f, 50.0f, 0.1f);
	SlXML::AccessF32(group, "fPreserveFOVDistance", &m_fPreserveFOVDistance, flags, -4.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fWeightDecreaseTime", &m_fWeightDecreaseTime, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessCurve(group, "fFovCurve-Time-Fov_Degrees", &m_fovCurve, flags, 0.0f, 1.0f, 1.0f);
	SlXML::AccessCurve(group, "fBoostLevelMul-Level-Multiplier", &m_boostLevelMulCurve, flags, 0.0f, 1.0f, 1.0f);
}

void SlCameraComponentFovDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "FovDef", flags, 0);
	SlXML::AccessBool(group, "m_bEnabled", &m_mBEnabled, flags);
	SlXML::AccessF32(group, "fFovAtMinSpeed", &m_fFovAtMinSpeed, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fFovMinSpeed", &m_fFovMinSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fFovAtMaxSpeed", &m_fFovAtMaxSpeed, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fFovMaxSpeed", &m_fFovMaxSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fFovAdjustScaleDistance", &m_fFovAdjustScaleDistance, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fFovLerpBackSpeed", &m_fFovLerpBackSpeed, flags, 0.0f, 360.0f, 1.0f);
}

void SlCameraComponentTargetSlideDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "TargetSlideDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fTargetOffsetAngle", &m_fTargetOffsetAngle, flags, 0.001f, 90.0f, 0.5f);
	SlXML::AccessF32(group, "fTargetOffsetAmount", &m_fTargetOffsetAmount, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "fTargetBlendSpeed", &m_fRate, flags, 0.01f, 20.0f, 0.01f);
}

void SlCameraComponentRubberNeckDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "RubberNeckDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fPosYOffset", &m_fPosYOffset, flags, -10.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fBlendTime", &m_fBlendTime, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "fSubjectWidthMul", &m_fSubjectWidthMul, flags, 0.01f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "fMinFov", &m_fMinFov, flags, 1.0f, 180.0f, 1.0f);
	SlXML::AccessF32(group, "fMaxFov", &m_fMaxFov, flags, 1.0f, 180.0f, 1.0f);
}

void SlCameraComponentCollisionDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "CollisionDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fMinDistToFocalPoint", &m_fMinDistToFocalPoint, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fSphereSize", &m_fSphereSize, flags, 0.0f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "fBlendSpeed", &m_fBlendSpeed, flags, 0.0f, 60.0f, 0.25f);
	SlXML::AccessF32(group, "fTimeAllowedToBlend", &m_fTimeAllowedToBlend, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "bUseRayCast", &m_bUseRayCast, flags);
	SlXML::AccessBool(group, "bDontBlend", &m_bDontBlend, flags);
	SlXML::AccessBool(group, "bIgnoreSubjectCollision", &m_bIgnoreSubjectCollision, flags);
	SlXML::AccessBool(group, "bSimpleMinDistCheck", &m_bSimpleMinDistCheck, flags);
}

void SlCameraTrackSideDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "TrackSideDef", flags, 0);
	SlXML::AccessF32(group, "fMinTimeOnCamera", &m_fMinTimeOnCamera, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessU32(group, "uPercentageUsed", &m_uPercentageUsed, flags, 0, 100);
	SlXML::AccessF32(group, "fMinCutTimeWhenFailed", &m_fMinCutTimeWhenFailed, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fMaxCutTimeWhenFailed", &m_fMaxCutTimeWhenFailed, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fSubjectWidthMul", &m_fSubjectWidthMul, flags, 0.0f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "fMinFov", &m_fMinFov, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fMaxFov", &m_fMaxFov, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fTargetOffsetY", &m_fTargetOffsetY, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fNewCameraMinSubjectDist", &m_fNewCameraMinSubjectDist, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(group, "fShakeFalloffPerSec", &m_fShakeFalloffPerSec, flags, 0.0f, 10.0f, 0.01f);
	m_shakeDef.Serialise(parent, flags);
	m_collisionDef.Serialise(parent, flags);
}

// (anonymous namespace)::AddPerlinNoise: the body takes the parent attribute and the name
// written with the parameter list used here.
namespace
{
	void AddPerlinNoise(SlCameraPerlinNoise* noise, SlXMLAttribute* parent, const char* name, unsigned int flags)
	{
		char key[256];
		SlXML::AccessGap(parent, name, flags);
		sprintf_s(key, 0x100, "%s.%s", name, "fYawScale");
		SlXML::AccessF32(parent, key, &noise->m_fYawScale, flags, 0.0f, 2.0f, 0.01f);
		sprintf_s(key, 0x100, "%s.%s", name, "fPitchScale");
		SlXML::AccessF32(parent, key, &noise->m_fPitchScale, flags, 0.0f, 2.0f, 0.01f);
		sprintf_s(key, 0x100, "%s.%s", name, "fRollScale");
		SlXML::AccessF32(parent, key, &noise->m_fRollScale, flags, 0.0f, 2.0f, 0.01f);
		sprintf_s(key, 0x100, "%s.%s", name, "fSmooth");
		SlXML::AccessF32(parent, key, &noise->m_fSmooth, flags, 0.0f, 1.0f, 0.01f);
		sprintf_s(key, 0x100, "%s.%s", name, "fPerlinPersitenc");
		SlXML::AccessF32(parent, key, &noise->m_fPerlinPersistence, flags, 0.0f, 10.0f, 0.01f);
		sprintf_s(key, 0x100, "%s.%s", name, "uPerlinOctaves");
		SlXML::AccessU32(parent, key, &noise->m_uPerlinOctaves, flags, 1, 0x14);
	}
}

void SlCameraComponentAccelDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "AccelDef", flags, 0);
	SlXML::AccessGap(group, "SpringAcceleration", flags);
	SlXML::AccessBool(group, "bAllowUpLag", &m_bAllowUpLag, flags);
	SlXML::AccessF32(group, "fLagStiffness", &m_fLagStiffness, flags, 0.0f, 10000.0f, 1.0f);
	SlXML::AccessF32(group, "fLagDamping", &m_fLagDamping, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fApplyY", &m_fApplyY, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fApplyXZ", &m_fApplyXZ, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "fMaxExtentY", &m_fMaxExtentY, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessF32(group, "fMaxExtentXZ", &m_fMaxExtentXZ, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessGap(group, "SpringAcceleration", flags);
	SlXML::AccessBool(group, "bAllowAccelSpring", &m_bAllowAccelSpring, flags);
	SlXML::AccessF32(group, "fDistStrength", &m_fDistStrength, flags, 0.0f, 100.0f, 0.5f);
	SlXML::AccessF32(group, "fDistDampening", &m_fDistDampening, flags, 0.0f, 100.0f, 0.5f);
	SlXML::AccessF32(group, "fDistMaxVel", &m_fDistMaxVel, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fDistMaxDist", &m_fDistMaxDist, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fWantedDistMulAccel", &m_fWantedDistMulAccel, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "fWantedDistMulDecel", &m_fWantedDistMulDecel, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "fWantedDistMaxMulSpeedAccel", &m_fWantedDistMaxMulSpeedAccel, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fHeightAdjust", &m_fHeightAdjust, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fPitchAdjust", &m_fPitchAdjust, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fAccelAdjustMul", &m_fAccelAdjustMul, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessGap(group, "PositionOnAcceleration", flags);
	SlXML::AccessBool(group, "bAllowAccelPosition", &m_bAllowAccelPosition, flags);
	SlXML::AccessF32(group, "fMaxDistOffsetOnAccel", &m_fMaxDistOffsetOnAccel, flags, -10.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "fMaxDistOffsetOnBrake", &m_fMaxDistOffsetOnBrake, flags, -10.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "fSpeedMul", &m_fSpeedMul, flags, 0.1f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fMaxDistDeltaOffsetUphill", &m_fMaxDistDeltaOffsetUphill, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fUphillAngleForMax", &m_fUphillAngleForMax, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fMaxDistDeltaOffsetDownhill", &m_fMaxDistDeltaOffsetDownhill, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fDownhillAngleForMax", &m_fDownhillAngleForMax, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fMaxDistHeightOffsetUphill", &m_fMaxDistHeightOffsetUphill, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "fMaxDistHeightOffsetDownhill", &m_fMaxDistHeightOffsetDownhill, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessGap(group, "JumpHeightOffsets", flags);
	SlXML::AccessBool(group, "bAllowJumpOffset", &m_bAllowJumpOffset, flags);
	SlXML::AccessF32(group, "fFallingHeightOffset", &m_fFallingHeightOffset, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fFallingBlendSpeed", &m_fFallingBlendSpeed, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fRisingHeightOffset", &m_fRisingHeightOffset, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fRisingBlendSpeed", &m_fRisingBlendSpeed, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fAccelerationRate", &m_fAccelerationRate, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fDecelerationRate", &m_fDecelerationRate, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "fLandingSpringStrength", &m_fLandingSpringStrength, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fLandingSpringDampening", &m_fLandingSpringDampening, flags, 0.0f, 50.0f, 0.1f);
	SlXML::AccessF32(group, "fLandingSpringUpDampening", &m_fLandingSpringUpDampening, flags, 0.0f, 50.0f, 0.1f);
	SlXML::AccessF32(group, "fLandingSpeedMul", &m_fLandingSpeedMul, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fLandingMaxSpeed", &m_fLandingMaxSpeed, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fLandingHeightTimeForMinOffset", &m_fLandingHeightTimeForMinOffset, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "fLandingHeightTimeForMaxOffset", &m_fLandingHeightTimeForMaxOffset, flags, 0.0f, 5.0f, 0.01f);
	AddPerlinNoise(&m_landShake, group, "LandShake", flags);
	SlXML::AccessF32(group, "fLandShakeMaxTime", &m_fLandShakeMaxTime, flags, 0.0f, 3.0f, 0.01f);
	SlXML::AccessF32(group, "fLandShakeRate", &m_fLandShakeRate, flags, 0.0f, 360.0f, 0.5f);
}

void SlCameraComponentImpactDef::Serialise(const char* name, SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessGap(group, "Impact", flags);
	SlXML::AccessF32(group, "fImpactStiffnessIn", &m_fImpactStiffnessIn, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fImpactDampingIn", &m_fImpactDampingIn, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fImpactStiffnessOut", &m_fImpactStiffnessOut, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fImpactDampingOut", &m_fImpactDampingOut, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "fImpactMaxSpringSpeed", &m_fImpactMaxSpringSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fImpactMinSpringSpeed", &m_fImpactMinSpringSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "fShakeSpeedDiffForMax", &m_fShakeSpeedDiffForMax, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessGap(group, "Shake", flags);
	SlXML::AccessF32(group, "fShakeFadeOnDuration", &m_fShakeFadeOnDuration, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(group, "fShakeDecayRate", &m_fShakeDecayRate, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fImpactMaxAngle", &m_fImpactMaxAngle, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fShakeRate", &m_fShakeRate, flags, 0.0f, 20.0f, 0.01f);
	char key[256];
	sprintf_s(key, 0x100, "%sShakePerlin", name);
	AddPerlinNoise(&m_shakePerlin, group, key, flags);
}

void SlCameraComponentShakeDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "ShakeDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fSpeedMinSpeed", &m_fSpeedMinSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fSpeedMaxSpeed", &m_fSpeedMaxSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fSpeedRateAtMaxSpeed", &m_fSpeedRateAtMaxSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fSpeedMaxAngleAtMaxShake", &m_fSpeedMaxAngleAtMaxShake, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fSpeedFocalDistance", &m_fSpeedFocalDistance, flags, 0.0f, 100.0f, 0.25f);
	AddPerlinNoise(&m_fSpeedPerlinNoise, group, "fSpeedPerlinNoise", flags);
	SlXML::AccessGap(group, "DeltaShake", flags);
	SlXML::AccessF32(group, "fSpeedMaxAngleAtMaxShakeBoost", &m_fSpeedMaxAngleAtMaxShakeBoost, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fSpeedMaxAngleAtMaxShakeUphill", &m_fSpeedMaxAngleAtMaxShakeUphill, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fSpeedMaxAngleAtMaxShakeDownhill", &m_fSpeedMaxAngleAtMaxShakeDownhill, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fDownhillAngleForMaxShake", &m_fDownhillAngleForMaxShake, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group, "fUphillAngleForMaxShake", &m_fUphillAngleForMaxShake, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group, "BumpShake", flags);
	SlXML::AccessBool(group, "bBumpEnabled", &m_bBumpEnabled, flags);
	SlXML::AccessVector(group, "vBumpVelMul", &m_vBumpVelMul, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessVector(group, "vBumpMaxSpringVel", &m_vBumpMaxSpringVel, flags, 0.0f, 200.0f, 0.2f);
	SlXML::AccessF32(group, "fBumpSpringStr", &m_fBumpSpringStr, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessGap(group, "Lean", flags);
	SlXML::AccessF32(group, "fLeanDecay", &m_fLeanDecay, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "fLeanGrow", &m_fLeanGrow, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "fLeanMinTimer", &m_fLeanMinTimer, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessVector(group, "vLeanOffset", &m_vLeanOffset, flags, -20.0f, 20.0f, 0.1f);
}

void SlCameraComponentGenShakeDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "GenShakeDef", flags, 0);
	SlXML::AccessBool(group, "bEnabled", &m_bEnabled, flags);
	SlXML::AccessF32(group, "fGenRateAtMaxSpeed", &m_fGenRateAtMaxSpeed, flags, 0.0f, 500.0f, 1.0f);
	SlXML::AccessF32(group, "fGenMaxAngleAtMaxShake", &m_fGenMaxAngleAtMaxShake, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "fGenFocalDistance", &m_fGenFocalDistance, flags, 0.0f, 100.0f, 0.25f);
	AddPerlinNoise(&m_fGenPerlinNoise, group, "fGenPerlinNoise", flags);
}

void SlCameraChaseParams::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (m_bUseEulerDef != 0)
	{
		m_eulerDef.Serialise(parent, flags);
	}
	if (m_bUseShakeDef != 0)
	{
		m_shakeDef.Serialise(parent, flags);
	}
	if (m_bUseGenShakeDef != 0)
	{
		m_genShakeDef.Serialise(parent, flags);
	}
	if (m_bUseImpactDef != 0)
	{
		m_impactDef.Serialise("ImpactDef", parent, flags);
	}
	if (m_bUseTargetSlideDef != 0)
	{
		m_targetSlideDef.Serialise(parent, flags);
	}
	if (m_bUseRubberNeckDef != 0)
	{
		m_rubberNeckDef.Serialise(parent, flags);
	}
	if (m_bUseCollisionDef != 0)
	{
		m_collisionDef.Serialise(parent, flags);
	}
	if (m_bUseAccelDef != 0)
	{
		m_accelDef.Serialise(parent, flags);
	}
	if (m_bUseFovDef != 0)
	{
		m_fovDef.Serialise(parent, flags);
	}
	if (m_bUseBoostDef != 0)
	{
		m_boostDef.Serialise(parent, flags);
	}
	SlXML::AccessVector(parent, "vTarget", &m_vTarget, flags, -20.0f, 20.0f, 0.1f);
	SlXML::AccessF32(parent, "fDistanceOffset", &m_fDistanceOffset, flags, -20.0f, 20.0f, 0.01f);
	SlXML::AccessF32(parent, "fBaseElevation", &m_fBaseElevation, flags, 0.0f, 1.5f, 0.01f);
	SlXML::AccessF32(parent, "fNearPlane", &m_fNearPlane, flags, 0.01f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "fFarPlane", &m_fFarPlane, flags, 1000.0f, 50000.0f, 100.0f);
	SlXML::AccessF32(parent, "m_fRollTargetXOffset", &m_mFRollTargetXOffset, flags, 0.0f, 10.0f, 0.01f);
}

// The definitions' defaults (constructors). Two floats come from globals set at startup
// (their values are not known statically).

SlCameraComponentImpactDef::SlCameraComponentImpactDef()
{
	m_fImpactStiffnessIn = 80.0f;
	m_bEnabled = 1;
	m_shakePerlin.m_uPerlinOctaves = 2;
	m_fImpactDampingIn = 6.0f;
	m_fImpactStiffnessOut = 5.0f;
	m_fImpactDampingOut = 1.0f;
	m_fImpactMaxSpringSpeed = 80.0f;
	m_fImpactMinSpringSpeed = 10.0f;
	m_fShakeSpeedDiffForMax = 80.0f;
	m_fShakeDecayRate = g_SlSharedFloat_0_75;
	m_fImpactMaxAngle = 3.0f;
	m_fShakeRate = 1.0f;
	m_fShakeFadeOnDuration = 0.0f;
	m_shakePerlin.m_fPerlinPersistence = 0.5f;
	m_shakePerlin.m_fPitchScale = 1.0f;
	m_shakePerlin.m_fRollScale = 1.0f;
	m_shakePerlin.m_fYawScale = 1.0f;
}

SlCameraComponentShakeDef::SlCameraComponentShakeDef()
{
	m_fSpeedMinSpeed = 50.0f;
	SlSimdMath::SlVec(_mm_setr_ps(3.0f, 2.2f, 1.5f, 0.0f)).Store(m_vBumpVelMul);
	m_fSpeedMaxSpeed = 130.0f;
	SlSimdMath::SlVec(_mm_setr_ps(20.0f, 20.0f, 20.0f, 0.0f)).Store(m_vBumpMaxSpringVel);
	m_fSpeedRateAtMaxSpeed = 0.0f;
	m_bEnabled = 1;
	m_bBumpEnabled = 0;
	m_fSpeedMaxAngleAtMaxShake = 0.6f;
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(m_vLeanOffset);
	m_fSpeedFocalDistance = 2.0f;
	m_fSpeedPerlinNoise.m_fYawScale = 0.35f;
	m_fSpeedPerlinNoise.m_fPitchScale = 0.12f;
	m_fSpeedPerlinNoise.m_fRollScale = 1.0f;
	m_fSpeedPerlinNoise.m_fPerlinPersistence = 0.16f;
	m_fSpeedPerlinNoise.m_fSmooth = 1.0f;
	m_fSpeedMaxAngleAtMaxShakeBoost = g_SlSharedFloat_0_3;
	m_fSpeedMaxAngleAtMaxShakeUphill = -0.3f;
	m_fSpeedMaxAngleAtMaxShakeDownhill = g_SlSharedFloat_0_3;
	m_fDownhillAngleForMaxShake = 35.0f;
	m_fUphillAngleForMaxShake = 35.0f;
	m_fBumpSpringStr = 5.5f;
	m_fLeanDecay = 1.2f;
	m_fLeanGrow = 2.0f;
	m_fLeanMinTimer = 0.25f;
}

// the shake definition, the collision values and the trackside values
SlCameraTrackSideDef::SlCameraTrackSideDef()
{
	m_collisionDef.m_fMinDistToFocalPoint = 3.5f;
	m_collisionDef.m_bDontBlend = 0;
	m_collisionDef.m_fSphereSize = 0.85f;
	m_collisionDef.m_bUseRayCast = 1;
	m_collisionDef.m_bIgnoreSubjectCollision = 1;
	m_collisionDef.m_fBlendSpeed = 6.0f;
	m_collisionDef.m_bEnabled = 1;
	m_collisionDef.m_bSimpleMinDistCheck = 1;
	m_collisionDef.m_fTimeAllowedToBlend = 0.2f;
	m_rayCollisionFlags = 0xFFFFFFFF;
	m_uPercentageUsed = 75;
	m_fMinTimeOnCamera = 1.0f;
	m_fMinCutTimeWhenFailed = 4.0f;
	m_fMaxCutTimeWhenFailed = 6.0f;
	m_fSubjectWidthMul = 2.5f;
	m_fMinFov = 25.0f;
	m_fMaxFov = 50.0f;
	m_fTargetOffsetY = 1.0f;
	m_fNewCameraMinSubjectDist = 15.0f;
	m_fShakeFalloffPerSec = g_SlSharedFloat_0_75;
}

SlCameraComponentGenShakeDef::SlCameraComponentGenShakeDef()
{
	m_fGenRateAtMaxSpeed = 350.0f;
	m_bEnabled = 1;
	m_fGenMaxAngleAtMaxShake = 0.4f;
	m_fGenFocalDistance = 2.0f;
	m_fGenPerlinNoise.m_fYawScale = 0.35f;
	m_fGenPerlinNoise.m_fPitchScale = 0.12f;
	m_fGenPerlinNoise.m_fRollScale = 1.0f;
	m_fGenPerlinNoise.m_fPerlinPersistence = 0.16f;
	m_fGenPerlinNoise.m_fSmooth = 1.0f;
}

SlCameraComponentAccelDef::SlCameraComponentAccelDef()
{
	m_fDistStrength = 10.0f;
	m_bAllowAccelSpring = 1;
	m_bAllowJumpOffset = 1;
	m_fDistDampening = 5.0f;
	m_bAllowAccelPosition = 0;
	m_bAllowUpLag = 0;
	m_fDistMaxVel = 2.0f;
	m_fDistMaxDist = 2.0f;
	m_fWantedDistMulAccel = 0.5f;
	m_fWantedDistMulDecel = 0.075f;
	m_fWantedDistMaxMulSpeedAccel = 55.0f;
	m_fHeightAdjust = g_SlSharedFloat_0_75;
	m_fPitchAdjust = -0.75f;
	m_fAccelAdjustMul = 0.0f;
	m_fFallingHeightOffset = 2.0f;
	m_fFallingBlendSpeed = 1.5f;
	m_fRisingHeightOffset = 0.5f;
	m_fRisingBlendSpeed = 1.0f;
	m_fAccelerationRate = 2.25f;
	m_fDecelerationRate = 40.0f;
	m_fLandingSpringStrength = 65.0f;
	m_fLandingSpringDampening = 1.0f;
	m_fLandingSpeedMul = 1.0f;
	m_fLandingSpringUpDampening = 10.0f;
	m_fLandingHeightTimeForMinOffset = 0.25f;
	m_fLandingHeightTimeForMaxOffset = 1.0f;
	m_fLandShakeMaxTime = 1.0f;
	m_fLandShakeRate = 200.0f;
	m_fLandingMaxSpeed = 20.0f;
	m_fMaxDistOffsetOnAccel = 4.0f;
	m_fMaxDistOffsetOnBrake = -2.0f;
	m_fSpeedMul = 1.0f;
	m_fMaxDistDeltaOffsetUphill = 0.6f;
	m_fUphillAngleForMax = 45.0f;
	m_fMaxDistDeltaOffsetDownhill = -1.25f;
	m_fDownhillAngleForMax = 45.0f;
	m_fMaxDistHeightOffsetUphill = 1.0f;
	m_fMaxDistHeightOffsetDownhill = -0.5f;
	m_fLagStiffness = 300.0f;
	m_fLagDamping = 30.0f;
	m_fApplyY = 0.8f;
	m_fApplyXZ = 0.0f;
	m_fMaxExtentY = 1.2f;
	m_fMaxExtentXZ = 1.2f;
}

SlCameraComponentBoostDef::SlCameraComponentBoostDef()
{
	m_fPreserveFOVDistance = -0.25f;
	m_fSpringStrRestore = 5.0f;
	m_fSpringDampRestore = 10.0f;
	m_bEnabled = 1;
	m_fWeightDecreaseTime = 0.6f;
	float samples[7] = { 0.0f, 13.91881f, 17.99f, 18.61f, 18.81f, 19.0f, 0.0f };
	m_fovCurve.Initialise(6, samples);
	m_fovCurve.SetXLimits(0.0f, 0.5f);
	samples[0] = 0.0f;
	samples[1] = 0.47172f;
	samples[2] = 0.75808f;
	samples[3] = 0.91161f;
	samples[4] = 0.97862f;
	samples[5] = 0.99811f;
	samples[6] = 1.0f;
	m_boostLevelMulCurve.Initialise(7, samples);
	m_boostLevelMulCurve.SetXLimits(0.0f, 6.0f);
}

SlCameraChaseParams::SlCameraChaseParams()
{
	m_collisionDef.m_fMinDistToFocalPoint = 3.5f;
	m_collisionDef.m_bUseRayCast = 1;
	m_collisionDef.m_bDontBlend = 0;
	m_collisionDef.m_fSphereSize = 0.85f;
	m_collisionDef.m_bIgnoreSubjectCollision = 1;
	m_collisionDef.m_bEnabled = 1;
	m_collisionDef.m_fBlendSpeed = 6.0f;
	m_collisionDef.m_bSimpleMinDistCheck = 1;
	m_collisionDef.m_fTimeAllowedToBlend = 0.2f;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.4f, 1.4f, 0.0f)).Store(m_vTarget);
	m_fDistanceOffset = -5.6f;
	m_bUseFovDef = 1;
	m_fBaseElevation = 0.12f;
	m_bUseEulerDef = 1;
	m_bUseAccelDef = 1;
	m_fNearPlane = 0.1f;
	m_bUseImpactDef = 1;
	m_bUseShakeDef = 1;
	m_fFarPlane = 10000.0f;
	m_bUseGenShakeDef = 1;
	m_bUseRubberNeckDef = 1;
	m_bUseTargetSlideDef = 1;
	m_mFRollTargetXOffset = 0.0f;
	m_bUseBoostDef = 1;
	m_bUseCollisionDef = 1;
}

// implicit: only the boost definition's two curves to destroy
SlCameraChaseParams::~SlCameraChaseParams()
{
}

void SlCameraChase::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const cameras = SlXML::AccessAttribute(parent, "Cameras", flags, 1);
	if (cameras != 0)
	{
		SlXMLAttribute* const camera = SlXML::AccessAttribute(cameras, m_name, flags, 0);
		if (camera != 0)
		{
			m_params.Serialise(camera, flags);
		}
	}
}
