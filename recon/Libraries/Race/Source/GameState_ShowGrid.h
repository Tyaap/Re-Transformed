#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

class GameState_ShowGrid : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081E3E0
    virtual void OnUpdate() override; // 0x0081E460
    virtual void OnExit() override; // 0x0081E450

    GameState_ShowGrid() {}

    StateTimer m_timer; // +0x10
};
