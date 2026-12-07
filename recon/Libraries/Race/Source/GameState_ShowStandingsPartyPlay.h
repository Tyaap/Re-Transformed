#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"

class CSizedStringGen;

class GameState_ShowStandingsPartyPlay : public StateBase
{
public:
    virtual void OnLoadResources() override; // 0x00827450
    virtual void OnEnter() override; // 0x00827340
    virtual void OnUpdate() override; // 0x00827560
    virtual void OnExit() override; // 0x00827B00

    GameState_ShowStandingsPartyPlay() {}

    int m_step; // +0x10
    unsigned int m_focus; // +0x14
    CSizedStringGen * m_nameTexts[10]; // +0x18
    CSizedStringGen * m_pointsTexts[10]; // +0x40
    StateTimer m_timer; // +0x68
};
