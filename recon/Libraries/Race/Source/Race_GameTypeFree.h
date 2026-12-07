#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"

class RacePosition;

class Race_GameTypeFree : public Race_GameTypeBase
{
public:
    virtual ~Race_GameTypeFree(); // 0x0088E8E0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00763360
    virtual int GetJumboMapMode() override; // 0x0052CCC0
    virtual void ModeUpdate(float) override; // 0x00764160

    // ~Race_GameTypeFree();  // 0x0071DE30
};
