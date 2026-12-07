#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacePosition;

class Race_GameTypeGrandPrixRace : public Race_GameTypeTrackBase
{
public:
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x0075B850
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A9BA0
    virtual int EnableGameNodes(unsigned int) override; // 0x007A9BB0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A9BC0
    virtual void ModeUpdate(float) override; // 0x007A9BD0

    Race_GameTypeGrandPrixRace();  // 0x007A9BE0 [vtable-ref]
};
