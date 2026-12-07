#pragma once
#include "StateBase.h"

// Guessed: the names (behaviour). The restart race state in m_stage (names kept from the old file-local consts).
enum RestartRaceStage
{
    RestartRaceStage_WaitForFade = 1,
    RestartRaceStage_Rebuild = 2,
    RestartRaceStage_Settle = 3,
};

class GameState_RestartRace : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0082A770
    virtual void OnUpdate() override; // 0x0082A7E0
    virtual void OnExit() override; // 0x0082A6F0

    GameState_RestartRace() {}

    static void ResetAudio();  // 0x0082A690

    RestartRaceStage m_stage; // +0x10
    unsigned int m_frames; // +0x14
};
