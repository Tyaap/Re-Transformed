#pragma once
#include "RewardInteresting.h"

class Racer;

class RewardProcessing
{
public:
	void ProcessStickers(Racer* racer, int place);  // 0x008C2890
	void AwardEndOfRaceStickers(Racer* racer, int place);  // 0x008C1750
	static void __stdcall UpdatePerformance(Racer* racer, int position);  // 0x008C1C50
	void AwardWinningStickers(Racer* racer);  // 0x008C1C90
	void FindInterestingStuff(int numRacers);  // 0x008C2610

	RewardInteresting m_shown[5]; // +0x0
	int m_count; // +0x3C
};

extern RewardProcessing gRewardProcess;  // 0x00C56528
