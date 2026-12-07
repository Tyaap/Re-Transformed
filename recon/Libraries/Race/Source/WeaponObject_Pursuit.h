#pragma once
#include "WeaponObjectEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"

class GameEffectAnimation;
class WeaponLaunchProperties;
class WeaponObject;

class WeaponObject_Pursuit : public WeaponObject_Mine
{
public:
    virtual ~WeaponObject_Pursuit() {} // 0x006C3070
    virtual void AddEffects(const WeaponLaunchProperties&) override; // 0x007DACD0
    virtual void UpdateEffect(GameEffectAnimation*, WeaponObject*) override; // 0x007DACF0
    virtual void EndEffect(GameEffectAnimation*, int) override; // 0x007DB060
    virtual void TriggerReloadEffect() {} // 0x0075B850

    WeaponObject_Pursuit() {}  // 0x006C1F90: the base weapon object and the effects member, nothing else

    WeaponObjectEffects m_effects; // +0x360
};
