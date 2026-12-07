#pragma once
#include "Libraries/Race/Source/WeaponSetup.h"

class SlXMLAttribute;

class WeaponSetup_Blast
{
public:
    WeaponSetup_Blast();
    // WeaponSetup_Blast();  // 0x008B0560
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B06B0

    const char * m_pDebugName; // +0x0
    float m_timer; // +0x4
    float m_collisionDuration; // +0x8
    float m_vFXDuration; // +0xC
    float m_repulsionDelay; // +0x10
    float m_hitRadiusMaxStart; // +0x14
    float m_hitRadiusMinStart; // +0x18
    float m_strengthMaxStart; // +0x1C
    float m_strengthMinStart; // +0x20
    float m_hitRadiusMaxEnd; // +0x24
    float m_hitRadiusMinEnd; // +0x28
    float m_strengthMaxEnd; // +0x2C
    float m_strengthMinEnd; // +0x30
    float m_arenaStrengthMultiplier; // +0x34
    float m_animOffset; // +0x38
    unsigned int m_continuousImpulses; // +0x3C
    float m_baseMass; // +0x40
    float m_massMultiplier; // +0x44
    unsigned int m_parentToOwner; // +0x48
    float m_launchSpeed; // +0x4C
    unsigned int m_boostLevel[3]; // +0x50
    float m_boostTime[3]; // +0x5C
    float m_boostTotal; // +0x68
    unsigned int m_useBoost; // +0x6C
    int m_implodeSlowdown; // +0x70
    int m_defaultNumShots; // +0x74
    int m_maxConcurrentShots; // +0x78
    int m_minConcurrentShots; // +0x7C
    float m_reloadTime; // +0x80
    unsigned int m_boostCameraEffect; // +0x84
    float m_flameVelMin; // +0x88
    float m_flameVelMax; // +0x8C
    float m_flameSpawnMin; // +0x90
    float m_flameSpawnMax; // +0x94
    float m_flameScaleMin; // +0x98
    float m_flameScaleMax; // +0x9C
    float m_flameRMin; // +0xA0
    float m_flameGMin; // +0xA4
    float m_flameBMin; // +0xA8
    float m_flameAMin; // +0xAC
    float m_flameRMax; // +0xB0
    float m_flameGMax; // +0xB4
    float m_flameBMax; // +0xB8
    float m_flameAMax; // +0xBC
    float m_warningBeepTime; // +0xC0
    int m_driverStatusEffect; // +0xC4
    float m_driverStatusDuration; // +0xC8
    unsigned int m_doScale; // +0xCC
    unsigned int m_doTranslation; // +0xD0
};

class WeaponSetup_BlastGroup : public WeaponSetup
{
public:
    WeaponSetup_BlastGroup() {}  // 0x007F1690, a header inline

    // WeaponSetup_BlastGroup();  // 0x007F1690
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B0F20

    WeaponSetup_Blast m_land; // +0x4
    WeaponSetup_Blast m_water; // +0xD8
    WeaponSetup_Blast m_air; // +0x1AC
};
