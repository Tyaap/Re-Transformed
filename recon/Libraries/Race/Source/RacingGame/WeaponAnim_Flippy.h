#pragma once

class GameEffectAnimation;
class GameEffectParticleSystem;
class WeaponObject;
namespace SlSimdMath { class SlMatrix4; }

class WeaponAnim_Flippy
{
public:
    WeaponAnim_Flippy();  // folded into ResourceList::ResourceList (0x00404320)
    void EndEffect(GameEffectAnimation*);  // 0x008ABDC0
    GameEffectAnimation* CreateAnimEffect(WeaponObject*);  // 0x008ABE00
    void UpdateAnimTransform(GameEffectAnimation*, WeaponObject*, const SlSimdMath::SlMatrix4&);  // 0x008AC170

    GameEffectParticleSystem * m_pParticles; // +0x0
};
