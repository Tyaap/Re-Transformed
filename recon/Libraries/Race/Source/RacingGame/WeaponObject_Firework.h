#pragma once
#include "SeCore/Common/SePtr.h"
#include "WeaponObject_Mine.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class SeInstanceEntityNode;
class SeInstanceNodeVapourTrail;
class WeaponLaunchProperties;
class WeaponObject;

class WeaponObject_Firework : public WeaponObject_Mine
{
public:
    virtual ~WeaponObject_Firework(); // 0x007F8790
    virtual void AddEffects(const WeaponLaunchProperties&) override; // 0x007F89B0
    virtual void UpdateEffect(GameEffectAnimation*, WeaponObject*) override; // 0x007F8550
    virtual void EndEffect(GameEffectAnimation*, int) override; // 0x007F85D0

    WeaponObject_Firework();  // 0x007F8670
    // ~WeaponObject_Firework();  // 0x007F8700
    void SetupTrail(SeInstanceEntityNode*, const char*, const char*, SePtr<SeInstanceNodeVapourTrail >&, float);  // 0x007F87D0

    GameEffectParticleSystem * m_pParticles; // +0x360
    SePtr<SeInstanceTransformNode > m_pRocketNode; // +0x364
    SePtr<SeInstanceNodeVapourTrail > m_pVapourTrail; // +0x36C
};
