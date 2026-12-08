#pragma once
// The scoring system's setup: GameDatabase::SetupScoringSystemData makes one (GameDatabase::m_scoringSystemData, 8
// bytes) and GameDatabase::CleanUp frees it. The constructor stores the racer info and builds the move setup from it.
// Nothing reads either member.
#include "ScoringMoveSetup.h"

class RacerInfo;

class ScoringSystemSetup
{
public:
	ScoringSystemSetup(const RacerInfo* racerInfo);  // 0x00558B30 folded into RacerCollisionResponseVehicleVehicle::RacerCollisionResponseVehicleVehicle on PC

	const RacerInfo* m_racerInfo; // +0x00
	ScoringMoveSetup m_moveSetup; // +0x04 (name guessed)
};
