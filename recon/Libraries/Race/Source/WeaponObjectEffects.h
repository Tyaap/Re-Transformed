#pragma once
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "WeaponFxDefinitionType.h"

class Racer;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObjectEffects
{
public:
	void Destroy();  // 0x007DADE0
	WeaponObjectEffects();  // 0x007DAAB0
	void Update(const SlSimdMath::SlMatrix4& matrix, float);  // 0x007DAB10
	void Create(const WeaponObject& weapon, const SlSimdMath::SlVector4& position, WeaponFx::FxDefinitionType type);  // 0x007DAB70

	Racer* m_pRacer; // +0x0
	GenericWeaponEffect m_mainEffect; // +0x4
	GenericWeaponEffect m_launchEffect; // +0x198
};
