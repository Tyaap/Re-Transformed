#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

class CSizedStringGen;

class GameState_ShowResultsPartyPlay : public StateBase
{
public:
    virtual void OnLoadResources() override; // 0x00824B80
    virtual void OnEnter() override; // 0x00825360
    virtual void OnUpdate() override; // 0x00825470
    virtual void OnExit() override; // 0x00825A70

    GameState_ShowResultsPartyPlay() {}  // 0x00704970

    int m_step; // +0x10
    unsigned int m_focus; // +0x14
    CSizedStringGen * m_nameTexts[10]; // +0x18
    CSizedStringGen * m_scoreTexts[10]; // +0x40
    CSizedStringGen * m_pointsTexts[10]; // +0x68
    StateTimer m_timer; // +0x90
};
