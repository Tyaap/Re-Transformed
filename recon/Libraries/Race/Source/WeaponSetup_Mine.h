#pragma once
#include "WeaponObjectSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponAutoAimSetup.h"
#include "WeaponLaunchSetupData.h"

class SlXMLAttribute;

class WeaponSetup_Mine
{
public:
    WeaponSetup_Mine();
    ~WeaponSetup_Mine() {}  // 0x006CD2A0: only the members and the bases to let go of
    // operator=(WeaponSetup_Mine const&);  // 0x007F1CA0
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B2550
    // WeaponSetup_Mine();  // 0x008B3040

    const char * m_pDebugName; // +0x0
    float m_time; // +0x4
    float m_rearFireTimeToPrimed; // +0x8
    float m_fwdFireTimeToPrimed; // +0xC
    float m_rearFireChargeUpDuration; // +0x10
    float m_rearFireChargeUpOffsetDistance; // +0x14
    float m_fwdFireChargeUpDuration; // +0x18
    float m_fwdFireChargeUpOffsetDistance; // +0x1C
    float m_innerTrackingRadius; // +0x20
    float m_outerTrackingRadius; // +0x24
    float m_unknown28; // +0x28
    float m_unknown2C; // +0x2C
    float m_reevaluateTargetTime; // +0x30
    float m_hitRadius; // +0x34
    float m_projHitRadius; // +0x38
    float m_unknown3C; // +0x3C
    float m_unknown40; // +0x40
    unsigned int m_unknown44; // +0x44 (an integer: stw on the Wii U, copied with mov)
    float m_modelScale; // +0x48
    float m_startScale; // +0x4C
    float m_scaleUpTime; // +0x50
    float m_projModelScale; // +0x54
    float m_projStartScale; // +0x58
    float m_projScaleUpTime; // +0x5C
    float m_launchYOffset; // +0x60
    float m_launchYBlendTime; // +0x64
    unsigned int m_defaultAsForwardStick; // +0x68
    unsigned int m_forwardStickFireForwards; // +0x6C
    unsigned int m_backStickFireForwards; // +0x70
    WeaponObjectSetup m_objectSetup; // +0x74
    float m_rearInitialOffset; // +0xC8
    float m_rearFinalOffset; // +0xCC
    float m_rearOffsetTime; // +0xD0
    float m_projLaunchSpeed; // +0xD4
    float m_projAcceleration; // +0xD8
    float m_projMaxSpeed; // +0xDC
    float m_homingMaxRange; // +0xE0
    unsigned int m_homingEnabled; // +0xE4
    float m_homingDirBlendRate; // +0xE8
    float m_homingStartDelay; // +0xEC
    float m_homingAcceleration; // +0xF0
    float m_homingMaxSpeed; // +0xF4
    float m_homingDeceleration; // +0xF8
    float m_arenaTargetMaxYDiff; // +0xFC
    float m_maxRange; // +0x100
    unsigned int m_reflectOnCollision; // +0x104
    float m_reflectRestitution; // +0x108
    int m_reflectMaxBounces; // +0x10C
    int m_defaultNumShots; // +0x110
    int m_maxConcurrentShots; // +0x114
    int m_minConcurrentShots; // +0x118
    unsigned int m_numLaunchVectors; // +0x11C
    float m_multShotDelay; // +0x120
    float m_reloadTime; // +0x124
    WeaponLaunchSetupData m_launchVectorsFront; // +0x128
    WeaponLaunchSetupData m_launchVectorsRear; // +0x14C
    WeaponAutoAimSetup m_autoAim; // +0x170
    unsigned int m_rearFireProjectiles; // +0x1C8
    int m_driverStatusEffect; // +0x1CC
    float m_driverStatusDuration; // +0x1D0
    int m_maxRacerCollisions; // +0x1D4
};
