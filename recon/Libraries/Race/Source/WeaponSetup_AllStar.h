#pragma once
#include "WeaponHitResult.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "AllStarGenericFxSetupParams.h"
#include "Libraries/Race/Source/RacingGame/VapourTrailParams.h"
#include "Libraries/Race/Source/RacingGame/WeaponHitLevel.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/WeaponSetup.h"

class RacerInfo;
class SlXMLAttribute;
class SlowdownSeverity;
class WeaponSetup_BlastGroup;
class WeaponSetup_ExplosionGroup;
class WeaponSetup_MineGroup;
class WeaponSetup_RocketGroup;

class WeaponSetup_AllStar
{
public:
    #include "WeaponSetupAllStarParams.inl"
    ~WeaponSetup_AllStar();
    WeaponSetup_AllStar();
    // ~WeaponSetup_AllStar();  // 0x007F1700
    void GetWeaponHitSetup(SlowdownSeverity&, unsigned int&, WeaponHitLevel) const;  // 0x007F17C0
    void GetExplosionHitSetup(SlowdownSeverity&, unsigned int&) const;  // 0x007F17E0
    // WeaponSetup_AllStar();  // 0x007F1C80
    void Serialise(SlXMLAttribute*, unsigned int, unsigned int);  // 0x007F23E0
    void Create(WeaponType, RacerInfo*);  // 0x007F24F0 [callgraph2]
    void CopySetup(const WeaponSetup_AllStar&, const WeaponSetup_AllStar&, const WeaponSetup_AllStar&, const WeaponSetup_AllStar&);  // 0x007F26D0

    int m_weaponType; // +0x0
    union { WeaponSetup_RocketGroup * m_pRocketGroup; WeaponSetup_MineGroup * m_pMineGroup; WeaponSetup_BlastGroup * m_pBlastGroup; }; // +0x4
    WeaponSetup_ExplosionGroup * m_pExplosionGroup; // +0x8
    RacerInfo * m_pRacerInfo; // +0xC
    AllStarSetupParams m_params; // +0x10
};

class WeaponSetup_RocketGroup : public WeaponSetup
{
public:
    virtual ~WeaponSetup_RocketGroup(); // 0x007F1BF0

    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B21E0

    WeaponSetup_Rocket m_landWaterAir; // +0x4
};
