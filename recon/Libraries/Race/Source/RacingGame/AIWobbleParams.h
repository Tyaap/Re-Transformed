#pragma once
// The parameters an AI behaviour's aim target message (0x2A, payload word 2) points at while the racer's controls are
// flipped: the racer's abilities profile, whose "flippy" members are the range of the sideways wobble added to the
// steering, the factor on the throttle and the range of the time between wobbles. Read by the car, boat and plane track
// behaviours (BehaviourAIBase).
#include "Libraries/Race/Source/AIProfileTypes.h"

typedef AIProfile_Abilities AIWobbleParams;
