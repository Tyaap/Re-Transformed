#pragma once
#include "WeaponObjectAllStarEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Blast.h"

class WeaponObject_AllStarBlast : public WeaponObject_Blast
{
public:
    virtual ~WeaponObject_AllStarBlast() {} // 0x006C46A0
    virtual void CreateExplosionEffects() override; // 0x007F78D0
    virtual void UpdateExplosionEffects(const SlSimdMath::SlMatrix4&, float) override; // 0x007F7890
    virtual void EndExplosionEffects() override; // 0x007F7880

    // The constructor: the base weapon object and the effects member, nothing else.
    WeaponObject_AllStarBlast()  // 0x006C4590
    {
    }
    // ~WeaponObject_AllStarBlast();  // 0x006C45F0

    WeaponObjectAllStarEffects m_allStarEffects; // +0x590
};
