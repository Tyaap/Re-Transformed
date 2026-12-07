#pragma once
#include "WeaponObjectSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponHomingChaseMode.h"
#include "Libraries/Race/Source/RacingGame/WeaponAutoAimSetup.h"
#include "WeaponLaunchSetupData.h"

class SlXMLAttribute;

class WeaponSetup_Rocket
{
public:
    WeaponSetup_Rocket();
    // ~WeaponSetup_Rocket();
    // operator=(WeaponSetup_Rocket const&);
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B11A0
    // WeaponSetup_Rocket();  // 0x008B2220

    const char * m_pDebugName; // +0x0
    WeaponObjectSetup m_objectSetup; // +0x4
    unsigned int m_renderDebug; // +0x58
    float m_time; // +0x5C
    float m_initSpeed; // +0x60
    float m_ownerVelocityFadeTime; // +0x64
    float m_acceleration; // +0x68
    float m_turnToTargetThreshold; // +0x6C
    float m_changeDirectionRate; // +0x70
    float m_startHomingTime; // +0x74
    float m_maxSpeed; // +0x78
    float m_maxSpeedAir; // +0x7C
    float m_warningDuration; // +0x80
    float m_maximumHomingTime; // +0x84
    unsigned int m_homeOntoTarget; // +0x88
    unsigned int m_followSpline; // +0x8C
    unsigned int m_animatedWarning; // +0x90
    unsigned int m_fireBackwards; // +0x94
    unsigned int m_useChaseMode; // +0x98
    float m_chaseOffsetZ; // +0x9C
    float m_chaseOffsetY; // +0xA0
    float m_chaseSnakingSpeed; // +0xA4
    float m_chaseSnakingMaxOffsetX; // +0xA8
    float m_chaseSnakingBreakLockonLimit; // +0xAC
    float m_chaseApproachSpeed; // +0xB0
    int m_defaultNumShots; // +0xB4
    int m_maxConcurrentShots; // +0xB8
    int m_minConcurrentShots; // +0xBC
    float m_multShotDelay; // +0xC0
    float m_reloadTime; // +0xC4
    float m_stopHomingDistanceToTarget; // +0xC8
    float m_chargeUpDuration; // +0xCC
    float m_chargeUpOffsetDistance; // +0xD0
    float m_chaseAccn; // +0xD4
    float m_chaseDuration; // +0xD8
    float m_chaseMinSpeed; // +0xDC
    float m_chaseMinSpeedAir; // +0xE0
    float m_boostBlockThreshold; // +0xE4
    float m_surfaceOffset; // +0xE8
    float m_surfaceOffsetMin; // +0xEC
    unsigned int m_followSplineUndulationsOnly; // +0xF0
    float m_hitRadius; // +0xF4
    unsigned int m_defaultFireFWD; // +0xF8
    unsigned int m_targetFirstPlace; // +0xFC
    float m_passTargetDistance; // +0x100
    float m_lerpToTargetOffsetDelay; // +0x104
    float m_lerpToTargetOffsetRate; // +0x108
    float m_targetOffsetRandMin; // +0x10C
    float m_targetOffsetRandMax; // +0x110
    float m_firstPlaceFollowTargetDuration; // +0x114
    float m_modelScale; // +0x118
    float m_modelScaleMax; // +0x11C
    float m_modelScaleTime; // +0x120
    unsigned int m_detectWaterSurface; // +0x124
    float m_expireDistFromTrack; // +0x128
    float m_rotationsPerSecond; // +0x12C
    unsigned int m_flippyEnabled; // +0x130
    float m_flippyTransitionInLiftTime; // +0x134
    float m_flippyTransitionInHoldTime; // +0x138
    float m_flippyTransitionInDropTime; // +0x13C
    float m_flippyTransitionInSpinsX; // +0x140
    float m_flippyTransitionInSpinsY; // +0x144
    float m_flippyTransitionInSpinsZ; // +0x148
    float m_flippyTransitionInOffset; // +0x14C
    float m_flippyTransitionOutTime; // +0x150
    float m_flippyTransitionOutSpins; // +0x154
    float m_flippyMaxTime; // +0x158
    float m_flippyLandMinSpeed; // +0x15C
    float m_flippySeaMinSpeed; // +0x160
    float m_flippyAirMinSpeed; // +0x164
    unsigned int m_flippyAirFlipX; // +0x168
    unsigned int m_flippyAirFlipY; // +0x16C
    unsigned int m_flippyEndOnCollision; // +0x170
    float m_gravity; // +0x174
    float m_catchUpTriggerDist; // +0x178
    float m_catchUpLeaveTime; // +0x17C
    float m_catchUpStartMoveUpTime; // +0x180
    float m_catchUpArriveOffset; // +0x184
    float m_catchUpFlyUpRate; // +0x188
    float m_chaseSurfaceOffsetModThreshold; // +0x18C
    float m_matchSpeedMin; // +0x190
    float m_matchSpeedDuration; // +0x194
    float m_matchSpeedMod; // +0x198
    WeaponSetupChaseMode m_chaseMode; // +0x19C
    WeaponAutoAimSetup m_autoAim; // +0x1DC
    WeaponLaunchSetupData m_launchVectors; // +0x234
    int m_driverStatusEffect; // +0x258
    float m_driverStatusDuration; // +0x25C
};
