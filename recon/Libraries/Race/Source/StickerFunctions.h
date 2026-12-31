#pragma once
#include "RewardInteresting.h"

class Racer;

class RewardProcessing
{
public:
	void ProcessStickers(Racer*, int);  // 0x008C2890
	void AwardEndOfRaceStickers(Racer*, int);  // 0x008C1750
	static void __stdcall UpdatePerformance(Racer*, int);  // 0x008C1C50
	void AwardWinningStickers(Racer*);  // 0x008C1C90
	void FindInterestingStuff(int);  // 0x008C2610

	RewardInteresting m_shown[5]; // +0x0
	int m_count; // +0x3C
};

extern RewardProcessing gRewardProcess;  // 0x00C56528
