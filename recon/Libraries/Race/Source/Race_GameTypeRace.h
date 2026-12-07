#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"

class RacePosition;

class Race_GameTypeRace : public Race_GameTypeBase
{
public:
    virtual ~Race_GameTypeRace(); // 0x0088E8E0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00763FE0
    virtual unsigned int Succeeded(int) override; // 0x007640A0
    virtual int GetJumboMapMode() override; // 0x0052CCC0
    virtual void ModeUpdate(float) override; // 0x00764160

    Race_GameTypeRace();  // 0x00763FC0 [vtable-ref]
};
