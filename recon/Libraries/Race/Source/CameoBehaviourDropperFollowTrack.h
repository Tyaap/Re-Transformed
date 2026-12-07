#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourDropper.h"

class CameoBehaviourDropperFollowTrack : public CameoBehaviourDropper
{
public:
    virtual ~CameoBehaviourDropperFollowTrack(); // 0x0082E080
    virtual void OnEnter() override; // 0x0082E120
    virtual void OnUpdate() override; // 0x0082E170
    virtual void UpdateSplinePosition() override; // 0x0082E1A0
    virtual float SetSplinePostion(float, unsigned int) override; // 0x0082E280

    CameoBehaviourDropperFollowTrack();  // 0x0082DFA0
    // ~CameoBehaviourDropperFollowTrack();  // 0x0082E000

    NavRacingLineTracker m_tracker; // +0x510
};
