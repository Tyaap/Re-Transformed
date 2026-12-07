#pragma once
#include "SeCore/Common/SePtr.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class SeInstanceNodeVapourTrail;
class SeInstanceTransformNode;
class WeaponObject;
namespace SlSimdMath { class SlMatrix4; }

class WeaponAnim_IceCannon
{
public:
    void StartNonHoming(GameEffectAnimation*);  // 0x008AC650
    void EndNonHoming(GameEffectAnimation*);  // 0x008AC670
    void UpdateAnimTransform(GameEffectAnimation*, WeaponObject*, const SlSimdMath::SlMatrix4&);  // 0x008AC6F0
    WeaponAnim_IceCannon();  // 0x008AC8D0
    void SetupTrail(SeInstanceTransformNode*, const char*, const char*, SePtr<SeInstanceNodeVapourTrail >&, float);  // 0x008AC930
    GameEffectAnimation* CreateAnimEffect(WeaponObject*, unsigned int);  // 0x008ACB20

    GameEffectParticleSystem * m_pParticles; // +0x0
    SePtr<SeInstanceNodeVapourTrail> m_vapourTrail; // +0x4
};
