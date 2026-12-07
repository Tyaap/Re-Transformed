#pragma once

// The plane audio tuning as a header static (the original's symbol g_PlnTwks, a local object in every source file that
// includes the header): each includer constructs its own copy at start-up. File name guessed.
#include "Libraries/Race/Source/RacingGame/VehicleAudioPlane.h"

static VehicleAudioPlane_Tweaks g_PlnTwks;
