#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

class CSizedStringGen;

class GameState_ShowResultsMatchMaking : public StateBase
{
public:
    virtual void OnLoadResources() override; // 0x00824B80
    virtual void OnEnter() override; // 0x00824A70
    virtual void OnUpdate() override; // 0x00824C90
    virtual void OnExit() override; // 0x008251F0

    GameState_ShowResultsMatchMaking() {}

    int m_step; // +0x10
    unsigned int m_focus; // +0x14
    StateTimer m_timer; // +0x18
    CSizedStringGen * m_scoreTexts[10]; // +0x24
    CSizedStringGen * m_nameTexts[10]; // +0x4C
    CSizedStringGen * m_pointsTexts[10]; // +0x74
};
