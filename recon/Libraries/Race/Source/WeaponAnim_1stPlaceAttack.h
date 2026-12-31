#pragma once
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"

class GameEffectAnimation;
class WeaponObject;

class WeaponAnim_1stPlaceAttack
{
public:
	WeaponAnim_1stPlaceAttack() : m_pEffect0(0), m_pEffect1(0) {}
	void UpdateEffect(GameEffectAnimation*, WeaponObject* weapon);  // 0x008AC360
	void EndEffect(GameEffectAnimation* animation);  // 0x008AC460
	GameEffectAnimation* CreateAnimEffect(WeaponObject* weapon);  // 0x008AC4B0

	GameEffectParticleSystem* m_pEffect0; // +0x0
	GameEffectParticleSystem* m_pEffect1; // +0x4
};
