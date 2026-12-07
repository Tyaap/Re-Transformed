#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"

class BehaviourAICarTrackLowLod : public BehaviourAICarTrack
{
public:
    virtual ~BehaviourAICarTrackLowLod(); // 0x008383F0
    virtual void OnEnter() override; // 0x00838380
    virtual void OnUpdate() override; // 0x008383C0
    virtual void OnExit() override; // 0x008383A0

    BehaviourAICarTrackLowLod();  // 0x00838320
};
