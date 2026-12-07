#pragma once
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"

class Racer;
class WeaponLauncherAllStarEffects;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObjectAllStarEffects
{
public:
    void Update(const SlSimdMath::SlMatrix4&, float);  // 0x007DAD40 [callgraph2]
    void Destroy();  // 0x007DADE0 [callgraph2]
    WeaponObjectAllStarEffects();  // 0x007DAE00
    void Create(const WeaponObject&, const SlSimdMath::SlVector4&, WeaponLauncherAllStarEffects&);  // 0x007DAE70 [callgraph3]

    Racer * m_pRacer; // +0x0
    GenericWeaponEffect m_first; // +0x4
    GenericWeaponEffect m_second; // +0x198
    float m_distance; // +0x32C
};
