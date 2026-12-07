#pragma once
#include "StateBase.h"

class GameState_SyncNetwork : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0083F9E0
    virtual void OnUpdate() override; // 0x0083FB30
    virtual void OnExit() override; // 0x0083F980

    GameState_SyncNetwork();  // 0x0083F960 [vtable-ref]

    unsigned int m_uReady; // +0x10
    int m_bAwaitingReady; // +0x14
    int m_bWaitingShown; // +0x18
};
