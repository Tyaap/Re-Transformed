#pragma once
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"

class Racer;
class WeaponLauncherAllStarEffects;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObjectAllStarEffects
{
public:
	void Update(const SlSimdMath::SlMatrix4& matrix, float distance);  // 0x007DAD40
	void Destroy();  // 0x007DADE0
	WeaponObjectAllStarEffects();  // 0x007DAE00
	void Create(const WeaponObject& weapon, const SlSimdMath::SlVector4& position, WeaponLauncherAllStarEffects& launcher);  // 0x007DAE70

	Racer* m_pRacer; // +0x0
	GenericWeaponEffect m_first; // +0x4
	GenericWeaponEffect m_second; // +0x198
	float m_distance; // +0x32C
};
