#pragma once
// The scoring move queues of ScoringMoveService (four of them): StaticQueue<ScoringMove, 16>.
// The constructor and Clear fill the moves with the empty move's id word.
#include "ScoringMove.h"
#include "Libraries/Race/Source/StaticQueue.h"

inline int StaticQueueFill(const ScoringMove& empty)
{
	return empty.m_id;
}

typedef StaticQueue<ScoringMove, 16> ScoringMoveQueue;
