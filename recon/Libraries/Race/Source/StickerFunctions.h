#pragma once
#include "Libraries/Race/Source/RewardInteresting.h"

class Racer;

class RewardProcessing
{
public:
    void AwardRacerStickers(Racer*, int);
    void AwardEndOfRaceStickers(Racer*, int);  // 0x008C1750
    static void __stdcall RecordFinish(Racer*, int);  // 0x008C1C50
    void AwardRaceStickers(Racer*);  // 0x008C1C90
    void FindInterestingStuff(int);  // 0x008C2610 [scored]
    // AwardRacerStickers(Racer*, int);  // 0x008C2890

    RewardInteresting m_shown[5]; // +0x0
    int m_count; // +0x3C
};
