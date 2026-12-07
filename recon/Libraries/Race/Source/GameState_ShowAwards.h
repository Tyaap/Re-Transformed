#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "CSizedStringGen.h"
#include "StateBase.h"

class GameState_ShowAwards : public StateBase
{
public:
    virtual void OnLoadResources() override; // 0x008239D0
    virtual void OnEnter() override; // 0x00823870
    virtual void OnUpdate() override; // 0x00823AE0
    virtual void OnExit() override; // 0x008240B0

    GameState_ShowAwards() {}

    unsigned int m_focus; // +0x10
    int m_step; // +0x14
    StateTimer m_timer; // +0x18
    CSizedStringGen * m_texts[25]; // +0x24
};
