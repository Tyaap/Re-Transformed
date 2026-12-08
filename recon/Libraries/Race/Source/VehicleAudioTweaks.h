#pragma once

// The general vehicle audio tuning as a header static (the original's symbol g_Twks, a local object in every source
// file that includes the header): each includer constructs its own copy at start-up. It brings WeaponFx.h: in the
// original every includer initialises the WeaponFx statics, then g_Twks.
#include "WeaponFx.h"
#include "VehicleAudio.h"

static VehicleAudioGeneral_Tweaks g_Twks;
