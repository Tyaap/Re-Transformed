#pragma once
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class Racer;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObjectEffects
{
public:
    void Destroy();  // 0x007DADE0 (folded with WeaponObjectAllStarEffects::Destroy)
    WeaponObjectEffects();  // 0x007DAAB0
    void Update(const SlSimdMath::SlMatrix4&, float);  // 0x007DAB10
    void Create(const WeaponObject&, const SlSimdMath::SlVector4&, WeaponFx::FxDefinitionType);  // 0x007DAB70

    Racer * m_pRacer; // +0x0
    GenericWeaponEffect m_mainEffect; // +0x4
    GenericWeaponEffect m_launchEffect; // +0x198
};
