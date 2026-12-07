#pragma once

// The boat audio tuning as a header static (the original's symbol g_BtTwks, a local object in every source file that
// includes the header): each includer constructs its own copy at start-up. File name guessed.
#include "Libraries/Race/Source/RacingGame/VehicleAudioBoat.h"

static VehicleAudioBoat_Tweaks g_BtTwks;
