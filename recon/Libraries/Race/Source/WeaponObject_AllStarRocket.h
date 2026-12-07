#pragma once
#include "WeaponObjectAllStarEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Rocket.h"

class WeaponLaunchProperties;

class WeaponObject_AllStarRocket : public WeaponObject_Rocket
{
public:
    virtual ~WeaponObject_AllStarRocket() {} // 0x006C2170
    virtual void CreateEffects(const WeaponLaunchProperties&) override; // 0x007E1010
    virtual void UpdateEffects(const SlSimdMath::SlMatrix4&) override; // 0x007E0FE0
    virtual void EndEffects() override; // 0x007E1000

    WeaponObject_AllStarRocket() {}  // 0x006C2110: the base weapon object and the effects member, nothing else

    WeaponObjectAllStarEffects m_allStarEffects; // +0x760
};
