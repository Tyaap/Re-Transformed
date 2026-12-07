#pragma once
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class AllStarGenericFxSetupParams;
class Racer;
namespace SlSimdMath { class SlMatrix4; }

// the track-oriented effect transform (WeaponLauncherAllStarEffects.cpp); the database lookups are in WeaponFxClasses.h
namespace WeaponFx {
void GetTrackOrientedTransform(const Racer&, const AllStarGenericFxSetupParams&, float, float&, SlSimdMath::SlMatrix4&);  // 0x008AAF80
}
