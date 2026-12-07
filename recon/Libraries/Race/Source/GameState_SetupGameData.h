#pragma once
#include "StateBase.h"

class GameState_SetupGameData : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081CD50
    virtual void OnUpdate() override; // 0x0081CDC0

    GameState_SetupGameData() {}

    int m_wait; // +0x10
};
