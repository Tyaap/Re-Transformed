#pragma once
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"

// A finishing place: the racer's index and why it finished (an eFinishReason, held as an int).
// RaceHandler::m_FinalPositions holds one per place; RaceHandler::AddFinisher fills it and
// RaceHandler::SortFinalPositions orders it.
class Finisher
{
public:
	int m_racer;   // 0xFF = none
	int m_reason;
};
