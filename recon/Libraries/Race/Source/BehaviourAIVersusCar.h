#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"

class BehaviourAIVersusCar : public BehaviourAICarTrack
{
public:
    virtual ~BehaviourAIVersusCar(); // 0x00830DF0
    virtual void OnEnter() override; // 0x00830CC0
    virtual void OnUpdate() override; // 0x00830CD0
    virtual void OnExit() override; // 0x00830E80
    virtual void UpdateControls() override; // 0x00830D30

    BehaviourAIVersusCar();  // 0x00830C60
};

class BehaviourAIVersusCarStart : public BehaviourAICarTrack
{
public:
    virtual ~BehaviourAIVersusCarStart(); // 0x00830EA0
    virtual void OnEnter() override; // 0x00830CC0
    virtual void OnUpdate() override; // 0x00830DA0
    virtual void OnExit() override; // 0x00830F30
    virtual void UpdateControls() override; // 0x00830DB0

    BehaviourAIVersusCarStart();  // 0x00830D40
};
