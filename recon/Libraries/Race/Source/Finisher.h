#pragma once
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
// Hand-written. A finishing place: the racer's index and why it finished (eFinishReason, as an int
// since the enum's values are not known). RaceHandler::m_FinalPositions holds one per place (the
// original's m_FinalPositions, 0x50 bytes); RaceHandler::AddFinisher fills it, SortFinalPositions(Finisher *, int)
// orders it. Member names are descriptive.
class Finisher
{
public:
	int m_racer;   // 0xFF = none
	int m_reason;
};
