#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacePosition;

class Race_GameTypeTimeTrial : public Race_GameTypeTrackBase
{
public:
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00763E20
    virtual void UpdateGameOverCheck() override; // 0x00763F80

    Race_GameTypeTimeTrial();  // 0x006A9F00
};
