#pragma once

// The car audio tuning as a header static (the original's symbol g_CarTwks, a local object in every source file that
// includes the header): each includer constructs its own copy at start-up. File name guessed.
#include "Libraries/Race/Source/RacingGame/VehicleAudioCar.h"

static VehicleAudioCar_Tweaks g_CarTwks;
