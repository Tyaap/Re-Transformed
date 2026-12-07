#pragma once
#include "StateBase.h"

// Guessed: the names (behaviour). The leaderboard write of the post Grand Prix state, in m_writeState.
enum GrandPrixWriteState
{
    GrandPrixWriteState_None = 0,  // nothing written yet
    GrandPrixWriteState_Writing = 1,  // the leaderboard write started
    GrandPrixWriteState_Done = 2,  // finished or nothing to write
    GrandPrixWriteState_Failed = 3,  // the write could not be started or failed
};

class GameState_PostResultsGrandPrix : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0083CD70
    virtual void OnUpdate() override; // 0x0083CD30

    GameState_PostResultsGrandPrix();  // 0x0083CD10 [vtable-ref]

    GrandPrixWriteState m_writeState; // +0x10
};
