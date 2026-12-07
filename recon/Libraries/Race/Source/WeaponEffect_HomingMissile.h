#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwards.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"

class WeaponEffectSetup;
namespace SlSimdMath { class SlVector4; }

class WeaponEffect_HomingMissile : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_HomingMissile() {} // 0x007F91E0
    virtual void InitialiseService() override; // 0x008B4DA0
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual int GetCollisionDir(const SlSimdMath::SlVector4&) override; // 0x008B4DC0
    virtual void EffectEnabled() override; // 0x008B4DD0
    virtual void InitialiseSetupParams(WeaponEffectSetup*) override; // 0x008B4E10
    virtual unsigned int GetSlowdownHalved(int hash) override { return hash == FM_RCCARDEFENCE; } // 0x007F91D0

    WeaponEffect_HomingMissile() : WeaponEffect_Base(GameEffectHash_None) {}
};
