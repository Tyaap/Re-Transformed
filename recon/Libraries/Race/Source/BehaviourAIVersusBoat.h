#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatTrack.h"

class BehaviourAIVersusBoat : public BehaviourAIBoatTrack
{
public:
    virtual ~BehaviourAIVersusBoat(); // 0x00830B40
    virtual void OnEnter() override; // 0x00830AE0
    virtual void OnUpdate() override; // 0x008309F0
    virtual void OnExit() { BehaviourAIBoatTrack::OnExit(); } // 0x0082AA10
    virtual void UpdateControls() override; // 0x00830A50

    BehaviourAIVersusBoat();  // 0x00830990
};

class BehaviourAIVersusBoatStart : public BehaviourAIBoatTrack
{
public:
    virtual ~BehaviourAIVersusBoatStart(); // 0x00830BD0
    virtual void OnEnter() override; // 0x00830AE0
    virtual void OnUpdate() override; // 0x00830AF0
    virtual void OnExit() { BehaviourAIBoatTrack::OnExit(); } // 0x0082AA10
    virtual void UpdateControls() override; // 0x00830B00

    BehaviourAIVersusBoatStart();  // 0x00830A80
};
