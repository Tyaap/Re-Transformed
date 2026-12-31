#pragma once

class GameEffectAnimation;
class GameEffectParticleSystem;
class WeaponObject;
namespace SlSimdMath { class SlMatrix4; }

class WeaponAnim_Flippy
{
public:
	WeaponAnim_Flippy();  // 0x00404320
	void EndEffect(GameEffectAnimation* animation);  // 0x008ABDC0
	GameEffectAnimation* CreateAnimEffect(WeaponObject* weapon);  // 0x008ABE00
	void UpdateAnimTransform(GameEffectAnimation* animation, WeaponObject* weapon, const SlSimdMath::SlMatrix4& matrix);  // 0x008AC170

	GameEffectParticleSystem* m_pParticles; // +0x0
};
