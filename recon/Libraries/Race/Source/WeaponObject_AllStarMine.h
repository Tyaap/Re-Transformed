#pragma once
#include "WeaponObjectAllStarEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"

class GameEffectAnimation;
class WeaponLaunchProperties;
class WeaponObject;

class WeaponObject_AllStarMine : public WeaponObject_Mine
{
public:
    virtual ~WeaponObject_AllStarMine() {} // 0x006C2050
    virtual void AddEffects(const WeaponLaunchProperties&) override; // 0x007DB070
    virtual void UpdateEffect(GameEffectAnimation*, WeaponObject*) override; // 0x007DB010
    virtual void EndEffect(GameEffectAnimation*, int) override; // 0x007DB060
    virtual void TriggerReloadEffect() {} // 0x0075B850

    WeaponObject_AllStarMine() {}  // 0x006C1FF0: the base weapon object and the effects member, nothing else

    WeaponObjectAllStarEffects m_allStarEffects; // +0x360
};
