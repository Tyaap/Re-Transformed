#pragma once
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"

class SlXMLAttribute;

class SlCameraComponentAccelDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B6810
    SlCameraComponentAccelDef();  // 0x004C5230

    unsigned int m_bAllowAccelSpring; // +0x0
    float m_fDistStrength; // +0x4
    float m_fDistDampening; // +0x8
    float m_fDistMaxVel; // +0xC
    float m_fDistMaxDist; // +0x10
    float m_fWantedDistMulAccel; // +0x14
    float m_fWantedDistMulDecel; // +0x18
    float m_fWantedDistMaxMulSpeedAccel; // +0x1C
    float m_fHeightAdjust; // +0x20
    float m_fPitchAdjust; // +0x24
    float m_fAccelAdjustMul; // +0x28
    unsigned int m_bAllowAccelPosition; // +0x2C
    float m_fMaxDistOffsetOnAccel; // +0x30
    float m_fSpeedMul; // +0x34
    float m_fMaxDistOffsetOnBrake; // +0x38
    float m_fMaxDistDeltaOffsetUphill; // +0x3C
    float m_fMaxDistHeightOffsetUphill; // +0x40
    float m_fUphillAngleForMax; // +0x44
    float m_fMaxDistDeltaOffsetDownhill; // +0x48
    float m_fMaxDistHeightOffsetDownhill; // +0x4C
    float m_fDownhillAngleForMax; // +0x50
    unsigned int m_bAllowUpLag; // +0x54
    float m_fLagStiffness; // +0x58
    float m_fLagDamping; // +0x5C
    float m_fApplyY; // +0x60
    float m_fApplyXZ; // +0x64
    float m_fMaxExtentY; // +0x68
    float m_fMaxExtentXZ; // +0x6C
    unsigned int m_bAllowJumpOffset; // +0x70
    float m_fFallingHeightOffset; // +0x74
    float m_fFallingBlendSpeed; // +0x78
    float m_fRisingHeightOffset; // +0x7C
    float m_fRisingBlendSpeed; // +0x80
    float m_fAccelerationRate; // +0x84
    float m_fDecelerationRate; // +0x88
    float m_fLandingSpringStrength; // +0x8C
    float m_fLandingSpringDampening; // +0x90
    float m_fLandingSpringUpDampening; // +0x94
    float m_fLandingSpeedMul; // +0x98
    float m_fLandingMaxSpeed; // +0x9C
    float m_fLandingHeightTimeForMaxOffset; // +0xA0
    float m_fLandingHeightTimeForMinOffset; // +0xA4
    float m_fLandShakeMaxTime; // +0xA8
    float m_fLandShakeRate; // +0xAC
    SlCameraPerlinNoise m_landShake; // +0xB0
};

#include "SlPhysics/Common/SlCoreDataCurve.h"

class SlCameraComponentBoostDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B66F0
    SlCameraComponentBoostDef();  // 0x004C53C0

    unsigned int m_bEnabled; // +0x0
    SlCoreDataCurve m_fovCurve; // +0x4
    SlCoreDataCurve m_boostLevelMulCurve; // +0x2C
    float m_fPreserveFOVDistance; // +0x54
    float m_fSpringStrRestore; // +0x58
    float m_fSpringDampRestore; // +0x5C
    float m_fWeightDecreaseTime; // +0x60
};

class SlCameraComponentCollisionDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7980

    float m_fMinDistToFocalPoint; // +0x0
    float m_fSphereSize; // +0x4
    float m_fBlendSpeed; // +0x8
    float m_fTimeAllowedToBlend; // +0xC
    unsigned int m_bUseRayCast; // +0x10
    unsigned int m_bDontBlend; // +0x14
    unsigned int m_bIgnoreSubjectCollision; // +0x18
    unsigned int m_bEnabled; // +0x1C
    unsigned int m_bSimpleMinDistCheck; // +0x20
};

class SlCameraComponentEulerDef
{
public:
    SlCameraComponentEulerDef() { m_fRollFwdSpeedForMaxRoll = 30.0f; m_fRollAngleFromSteering = 2.5f; m_fRollFraction = 0.2f; m_fRollRadsSec = 3.0f; m_fVelocityBlend = 1.0f; m_fVelocityBlendDrift = 0.7f; m_fVelocityBlendLowSpeed = 0.0f; m_fVelForNormalBlendMPH = 10.0f; m_fPitchFrameLerpAmount = 0.1f; m_fYawFrameLerpAmount = 0.1f; }  // inlined into SlCameraChaseParams, before the accel def
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B6510

    float m_fYawFrameLerpAmount; // +0x0
    float m_fPitchFrameLerpAmount; // +0x4
    float m_fRollFwdSpeedForMaxRoll; // +0x8
    float m_fRollAngleFromSteering; // +0xC
    float m_fRollFraction; // +0x10
    float m_fRollRadsSec; // +0x14
    float m_fVelocityBlendDrift; // +0x18
    float m_fVelocityBlend; // +0x1C
    float m_fVelocityBlendLowSpeed; // +0x20
    float m_fVelForNormalBlendMPH; // +0x24
};

class SlCameraComponentFovDef
{
public:
    SlCameraComponentFovDef() { m_fFovAtMinSpeed = 55.0f; m_fFovMinSpeed = 40.0f; m_mBEnabled = 1; m_fFovAtMaxSpeed = 65.0f; m_fFovMaxSpeed = 120.0f; m_fFovAdjustScaleDistance = 0.25f; m_fFovLerpBackSpeed = 50.0f; }  // inlined into SlCameraChaseParams, before the accel def
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7260

    unsigned int m_mBEnabled; // +0x0
    float m_fFovAtMinSpeed; // +0x4
    float m_fFovMinSpeed; // +0x8
    float m_fFovAtMaxSpeed; // +0xC
    float m_fFovMaxSpeed; // +0x10
    float m_fFovAdjustScaleDistance; // +0x14
    float m_fFovLerpBackSpeed; // +0x18
};

class SlCameraComponentGenShakeDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B76F0
    SlCameraComponentGenShakeDef();  // 0x004C51C0

    unsigned int m_bEnabled; // +0x0
    float m_fGenRateAtMaxSpeed; // +0x4
    float m_fGenMaxAngleAtMaxShake; // +0x8
    float m_fGenFocalDistance; // +0xC
    SlCameraPerlinNoise m_fGenPerlinNoise; // +0x10
};

#include "SlPhysics/Common/Camera/SlSharedFloats.h"

class SlCameraComponentRubberNeckDef
{
public:
    SlCameraComponentRubberNeckDef() { m_fPosYOffset = g_SlSharedFloat_0_3; m_bEnabled = 0; m_fBlendTime = 0.35f; m_fSubjectWidthMul = 1.8f; m_fMinFov = 5.0f; m_fMaxFov = 80.0f; }  // inlined into SlCameraChaseParams, before the boost def
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7880

    float m_fPosYOffset; // +0x0
    float m_fBlendTime; // +0x4
    float m_fSubjectWidthMul; // +0x8
    float m_fMinFov; // +0xC
    float m_fMaxFov; // +0x10
    unsigned int m_bEnabled; // +0x14
};
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

class SlCameraComponentShakeDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7380
    SlCameraComponentShakeDef();  // 0x004C06D0

    unsigned int m_bEnabled; // +0x0
    unsigned int m_bBumpEnabled; // +0x4
    float m_fSpeedMinSpeed; // +0x8
    float m_fSpeedMaxSpeed; // +0xC
    float m_fSpeedRateAtMaxSpeed; // +0x10
    float m_fSpeedMaxAngleAtMaxShake; // +0x14
    float m_fSpeedFocalDistance; // +0x18
    SlCameraPerlinNoise m_fSpeedPerlinNoise; // +0x1C
    float m_fSpeedMaxAngleAtMaxShakeBoost; // +0x34
    float m_fSpeedMaxAngleAtMaxShakeUphill; // +0x38
    float m_fSpeedMaxAngleAtMaxShakeDownhill; // +0x3C
    float m_fDownhillAngleForMaxShake; // +0x40
    float m_fUphillAngleForMaxShake; // +0x44
    SlSimdMath::SlVector4 m_vBumpVelMul; // +0x50
    SlSimdMath::SlVector4 m_vBumpMaxSpringVel; // +0x60
    float m_fBumpSpringStr; // +0x70
    float m_fLeanDecay; // +0x74
    float m_fLeanGrow; // +0x78
    float m_fLeanMinTimer; // +0x7C
    SlSimdMath::SlVector4 m_vLeanOffset; // +0x80
};

class SlCameraComponentTargetSlideDef
{
public:
    SlCameraComponentTargetSlideDef() { m_bEnabled = 0; m_fTargetOffsetAngle = 15.0f; m_fTargetOffsetAmount = 1.5f; m_fRate = 2.5f; }  // inlined into SlCameraChaseParams, before the boost def
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B77C0

    float m_fTargetOffsetAngle; // +0x0
    float m_fTargetOffsetAmount; // +0x4
    float m_fRate; // +0x8
    unsigned int m_bEnabled; // +0xC
};

class SlCameraComponentImpactDef
{
public:
    SlCameraComponentImpactDef();  // 0x00451CC0
    void Serialise(const char*, SlXMLAttribute*, unsigned int);  // 0x004B6FE0

    unsigned int m_bEnabled; // +0x0
    float m_fImpactStiffnessIn; // +0x4
    float m_fImpactDampingIn; // +0x8
    float m_fImpactStiffnessOut; // +0xC
    float m_fImpactDampingOut; // +0x10
    float m_fImpactMaxSpringSpeed; // +0x14
    float m_fImpactMinSpringSpeed; // +0x18
    SlCameraPerlinNoise m_shakePerlin; // +0x1C
    float m_fShakeDecayRate; // +0x34
    float m_fShakeFadeOnDuration; // +0x38
    float m_fShakeRate; // +0x3C
    float m_fImpactMaxAngle; // +0x40
    float m_fShakeSpeedDiffForMax; // +0x44
};

class SlCameraChaseParams
{
public:
    ~SlCameraChaseParams();
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7C90
    SlCameraChaseParams();  // 0x004C55F0
    // ~SlCameraChaseParams();  // 0x004C59E0
    // ~SlCameraChaseParams();  // 0x006DA770

    SlSimdMath::SlVector4 m_vTarget; // +0x0
    float m_fDistanceOffset; // +0x10
    float m_fBaseElevation; // +0x14
    float m_fNearPlane; // +0x18
    float m_fFarPlane; // +0x1C
    float m_mFRollTargetXOffset; // +0x20
    SlCameraComponentFovDef m_fovDef; // +0x24
    SlCameraComponentEulerDef m_eulerDef; // +0x40
    SlCameraComponentAccelDef m_accelDef; // +0x68
    SlCameraComponentImpactDef m_impactDef; // +0x130
    SlCameraComponentShakeDef m_shakeDef; // +0x180
    SlCameraComponentGenShakeDef m_genShakeDef; // +0x210
    SlCameraComponentRubberNeckDef m_rubberNeckDef; // +0x238
    SlCameraComponentTargetSlideDef m_targetSlideDef; // +0x250
    SlCameraComponentBoostDef m_boostDef; // +0x260
    SlCameraComponentCollisionDef m_collisionDef; // +0x2C4
    unsigned int m_bUseFovDef; // +0x2E8
    unsigned int m_bUseEulerDef; // +0x2EC
    unsigned int m_bUseAccelDef; // +0x2F0
    unsigned int m_bUseImpactDef; // +0x2F4
    unsigned int m_bUseShakeDef; // +0x2F8
    unsigned int m_bUseGenShakeDef; // +0x2FC
    unsigned int m_bUseRubberNeckDef; // +0x300
    unsigned int m_bUseTargetSlideDef; // +0x304
    unsigned int m_bUseBoostDef; // +0x308
    unsigned int m_bUseCollisionDef; // +0x30C
};

class SlCameraTrackSideDef
{
public:
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x004B7AA0
    SlCameraTrackSideDef();  // 0x004C07C0

    unsigned int m_uPercentageUsed; // +0x0
    float m_fMinTimeOnCamera; // +0x4
    float m_fMinCutTimeWhenFailed; // +0x8
    float m_fMaxCutTimeWhenFailed; // +0xC
    float m_fSubjectWidthMul; // +0x10
    float m_fMinFov; // +0x14
    float m_fMaxFov; // +0x18
    float m_fTargetOffsetY; // +0x1C
    float m_fNewCameraMinSubjectDist; // +0x20
    float m_fShakeFalloffPerSec; // +0x24
    unsigned int m_rayCollisionFlags; // +0x28
    SlCameraComponentShakeDef m_shakeDef; // +0x30
    SlCameraComponentCollisionDef m_collisionDef; // +0xC0
};
