#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatTrack.h"

class BehaviourAIBoatTrackLowLod : public BehaviourAIBoatTrack
{
public:
    virtual ~BehaviourAIBoatTrackLowLod(); // 0x008370F0
    virtual void OnEnter() override; // 0x00837080
    virtual void OnUpdate() override; // 0x008370C0
    virtual void OnExit() override; // 0x008370A0

    BehaviourAIBoatTrackLowLod();  // 0x00837020
};
