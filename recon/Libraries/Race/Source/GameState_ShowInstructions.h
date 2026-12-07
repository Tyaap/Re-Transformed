#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

class GameState_ShowInstructions : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081E370
    virtual void OnUpdate() override; // 0x0081E3A0

    GameState_ShowInstructions() {}

    StateTimer m_timer; // +0x10
};
