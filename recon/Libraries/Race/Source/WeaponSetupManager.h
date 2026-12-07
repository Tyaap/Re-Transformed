#pragma once
#include "Libraries/Race/Source/WeaponSetup.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "WeaponSetup_Rocket.h"
#include "WeaponSetup_ExplosionGroup.h"
#include "WeaponSetup_1stPlaceAttack.h"
#include "WeaponSetup_RCHomingMissile.h"
#include "WeaponSetup_AllStar.h"
#include "WeaponHitSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"
#include "FirstPlaceAttackVarients.h"
#include "Libraries/Race/Source/RacingGame/RCHomingVarients.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class SlXMLAttribute;

class WeaponSetupManager
{
public:
    ~WeaponSetupManager() {}  // 0x006CDBB0
    void SerialiseAllStar(SlXMLAttribute*, SlXMLAttribute*);  // 0x007F2800
    WeaponSetup_Rocket* GetRocketSetup(WeaponType) const;  // 0x007F29B0
    WeaponSetup_Mine * GetAllStarMineSetup(WeaponSurfaceTypes, const Racer&) const;  // 0x007F29D0
    WeaponSetup_Blast * GetAllStarBlastSetup(WeaponSurfaceTypes, const Racer&) const;  // 0x007F2A20
    WeaponSetup_Boost * GetBoostSetup(WeaponSurfaceTypes) const;  // 0x007F2A70
    WeaponSetup_1stPlaceAttack* Get1stPlaceAttackSetup(FirstPlaceAttackVarients) const;  // 0x007F2A80
    WeaponSetup_RCHomingMissile* GetRCHomingMissileSetup(RCHomingVarients) const;  // 0x007F2AA0
    WeaponSetup_Shield * GetShieldSetup(WeaponType, WeaponSurfaceTypes) const;  // 0x007F2AC0
    void SerialiseRocketVariants(SlXMLAttribute*, unsigned int);  // 0x007F2AD0
    WeaponSetup_AllStar * GetAllStarSetup(const Racer*) const;  // 0x007F2BB0 [callgraph3]
    void Serialise1stPlaceAttackVariants(SlXMLAttribute*, unsigned int);  // 0x007F2BE0
    void SerialiseRCHomingMissileVariants(SlXMLAttribute*, unsigned int);  // 0x007F2C40
    void Create();  // 0x007F2CB0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007F2D20 [callgraph2]
    WeaponSetup_Rocket * GetRocketSetup(unsigned int, const Racer*) const;  // 0x007F2E50
    WeaponSetup_Mine * GetMineSetup(WeaponType, WeaponSurfaceTypes, const Racer*) const;  // 0x007F2EA0
    WeaponSetup_Blast * GetBlastSetup(WeaponType, WeaponSurfaceTypes, const Racer*) const;  // 0x007F2F00
    WeaponSetup_Explosion * GetExplosionSetup(WeaponType, WeaponSurfaceTypes, const Racer*) const;  // 0x007F2F50
    WeaponSetupManager();  // 0x007F3020 [file-fp]
    void SetDebugNames() const;  // 0x007F31E0
    void Serialise(const char*);  // 0x007F34E0

    const char * m_pName; // +0x0
    WeaponSetup_Boost m_boost; // +0x4
    WeaponSetup_Shield m_shields[2]; // +0x8
    WeaponSetup_MineGroup m_mineGroups[3]; // +0x68
    WeaponSetup_BlastGroup m_blasts; // +0x110C
    WeaponSetup_Rocket m_rockets[20]; // +0x138C
    WeaponSetup_ExplosionGroup m_explosions[4]; // +0x430C
    WeaponSetup_1stPlaceAttack m_firstPlaceAttacks[2]; // +0x44BC
    WeaponSetup_RCHomingMissile m_rcHomingMissiles[4]; // +0x526C
    char m_unknown5D7C[0x4];
    WeaponSetup_AllStar m_allStarBlast; // +0x5D80
    WeaponSetup_AllStar m_allStarMine; // +0x5E30
    WeaponSetup_AllStar m_allStarRocket; // +0x5EE0
    WeaponSetup_AllStar m_allStarFourth; // +0x5F90
    WeaponSetup_AllStar m_allStarCharacters[35]; // +0x6040
    WeaponHitSetup m_weaponHit; // +0x7850
    char m_unknown791C[0x4]; // up to the class size 0x7920
};
