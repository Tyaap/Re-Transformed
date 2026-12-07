#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

// Guessed: the names (behaviour). The podium sequence in m_state (names kept from the anonymous enum of the .cpp).
enum PodiumSequenceState
{
    PodiumSequenceState_ButtonBarIn = 0,  // wait for the button bar to finish appearing
    PodiumSequenceState_Showing = 1,  // wait for the display time or a skip press
    PodiumSequenceState_ButtonBarOut = 2,  // wait for the button bar to finish going away
    PodiumSequenceState_Leave = 3,  // go to the next game state
    PodiumSequenceState_LeaveNoScene = 4,  // the same, and the only state that runs without a scene manager
};

class GameState_ShowPodiumSequence : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081EDC0
    virtual void OnUpdate() override; // 0x0081EE70
    virtual void OnExit() override; // 0x0081EF50

    GameState_ShowPodiumSequence() {}

    PodiumSequenceState m_state; // +0x10
    StateTimer m_timer; // +0x14
    unsigned int m_focus; // +0x20
};
