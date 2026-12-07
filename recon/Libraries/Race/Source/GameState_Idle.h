#pragma once
#include "StateBase.h"

class GameState_Idle : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081CAD0
    virtual void OnExit() override; // 0x0081CAE0

    GameState_Idle() {}
};
