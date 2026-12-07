#pragma once

// The general vehicle audio tuning as a header static (the original's symbol g_Twks, a local object in
// every source file that includes the header): each includer constructs its own copy at start-up.
// It brings WeaponFx.h: in the original every includer initialises the WeaponFx statics, then g_Twks (the
// Wii U objects with g_Twks = 462 of the 473 with the WeaponFx statics; the other 11 include WeaponFx.h).
#include "Libraries/Race/Source/WeaponFx.h"
#include "Libraries/Race/Source/VehicleAudio.h"

static VehicleAudioGeneral_Tweaks g_Twks;
