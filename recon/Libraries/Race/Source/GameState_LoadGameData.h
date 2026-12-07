#pragma once
#include "StateBase.h"

class GameState_LoadGameData : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081CAF0
    virtual void OnUpdate() override; // 0x0081CCE0
    virtual void OnExit() override; // 0x0081CB90

    GameState_LoadGameData() {}

    void ValidateLevel();  // 0x0081CBC0

    int m_fruitMachineState; // +0x10
    unsigned int m_levelValidated; // +0x14
};
