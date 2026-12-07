#pragma once
#include "StateBase.h"

// Guessed: the names (behaviour). The leaderboard write of the post online results state, in m_state (names kept from the old file-local consts).
enum OnlineResultsWriteState
{
    OnlineResultsWriteState_None = 0,
    OnlineResultsWriteState_Writing = 1,
    OnlineResultsWriteState_Done = 2,
    OnlineResultsWriteState_Failed = 3,
};

class GameState_PostResultsOnline : public StateBase
{
public:
    virtual void OnEnter() override; // 0x008189B0
    virtual void OnUpdate() override; // 0x00818550
    virtual void OnExit() override; // 0x00818520

    GameState_PostResultsOnline();  // 0x00818500 [vtable-ref]
    void CalcNewRanks();  // 0x00818620
    int GetMyNewRank();  // 0x008188D0

    OnlineResultsWriteState m_state; // +0x10
    int m_game; // +0x14
};
