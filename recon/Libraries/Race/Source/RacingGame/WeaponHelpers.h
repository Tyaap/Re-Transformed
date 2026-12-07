#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"

class GameEffectParticleSystem;
class GenericWeaponEffect;
class NavRacingLineTracker;
class Racer;
class SeInstanceNode;
class SlBody;
class WeaponObject;
class WeaponSetupManager;
namespace Siff { namespace NavData { class NavRacingLineRef; }}
namespace Siff { namespace NavData { class NavWaypointLink; }}
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

namespace WeaponHelpers
{
    void NearestPointToLine(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x007F3650 [callgraph2]
    void StopParticleSystem(GameEffectParticleSystem*&);  // 0x007F36B0
    WeaponSetupManager * GetWeaponSetupManager();  // 0x007F36E0 [callgraph3]
    WeaponSurfaceTypes GetSurfaceTypeFromDriveMode(const Racer*);  // 0x007F36F0 [callgraph2]
    SlSimdMath::SlVector4 GetIdealFireDirection(const SlBody&, float);  // 0x007F3720 [callgraph2]
    int FindRacingLineIndex(Siff::NavData::NavWaypointLink*, int, Siff::NavData::NavRacingLineRef*);  // 0x007F38B0
    int HasLineOfSight(Racer*, Racer*, const SlSimdMath::SlSimdFloat&);  // 0x007F3930
    int ShareConnectingRacingLine(NavRacingLineTracker*, Racer*, const SlSimdMath::SlVector4&);  // 0x007F3A20
    void CreateParticleSystem(GameEffectParticleSystem*&, GenHashTable_GameEffectHashes, SePtr<SeInstanceNode >, float);  // 0x007F3AD0 [callgraph2]
    void CreateGenericEffect_Launch(GenericWeaponEffect&, const WeaponObject&, const SlSimdMath::SlVector4&);  // 0x007F3C00
    void CreateGenericEffect_Impact(SePtr<SeInstanceNode >, GenericWeaponEffect&, const WeaponObject&, const SlSimdMath::SlVector4&);  // 0x007F3CC0 [scored]
    void CreateGenericEffect_ExplosionStatus(GenericWeaponEffect&, WeaponFx::FxDefinitionType, const Racer&, WeaponType, const SlSimdMath::SlVector4&, SePtr<SeInstanceNode >);  // 0x007F3D70 [scored]
}
