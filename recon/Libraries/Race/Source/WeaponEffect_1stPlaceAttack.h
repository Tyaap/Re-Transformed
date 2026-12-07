#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwards.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"

class WeaponEffectSetup;

class WeaponEffect_1stPlaceAttack : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_1stPlaceAttack() {} // 0x007F9040
    virtual void InitialiseService() override; // 0x008B4D30
    virtual void UpdateService(float) override; // 0x008B4D50
    virtual void InitialiseSetupParams(WeaponEffectSetup*) override; // 0x008B4D80
    virtual unsigned int GetSlowdownHalved(int hash) override { return hash == FM_SWARMDEFENCE; } // 0x007F9030

    WeaponEffect_1stPlaceAttack() : WeaponEffect_Base(GameEffectHash_SwarmStatus_01) {}
};
