#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneTrack.h"

class BehaviourAIPlaneTrackLowLod : public BehaviourAIPlaneTrack
{
public:
    virtual ~BehaviourAIPlaneTrackLowLod(); // 0x008348D0
    virtual void OnEnter() override; // 0x00830820
    virtual void OnUpdate() override; // 0x008348B0

    BehaviourAIPlaneTrackLowLod();  // 0x00834850
};
