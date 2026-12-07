#pragma once
#include "Libraries/Race/Source/StateBase.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

class CSizedStringGen;

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowSelectDifficulty : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowSelectDifficulty(); // 0x00705150
    virtual void OnEnter() override; // 0x00829530
    virtual void OnUpdate() override; // 0x0082A1A0
    virtual void OnExit() override; // 0x00829960

    virtual void TouchMenu_AreaPressed(unsigned int) override;
    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int);  // 0x00829A10 (IMouseMenu slot 4, this at +0x14)
    virtual void MouseMenu_AreaRollOver(unsigned int) override;

    GameState_ShowSelectDifficulty() {}  // 0x00704B00
    void DisplayGPInfo();  // 0x00829750
    void DisplaySRInfo();  // 0x00829890
    void DisplayWTInfo();  // 0x00829A50
    void DisplayInfo();  // 0x00829F80 [callers2]
    void SetDifficulty(unsigned int, bool);  // 0x00829FD0

    int m_step; // +0x18
    unsigned int m_maxSelection; // +0x1C
    bool m_goBack; // +0x20
    unsigned int m_selected; // +0x24
    CSizedStringGen * m_texts[2]; // +0x28
    unsigned int m_focus; // +0x30
    bool m_reselected; // +0x34
};

#include "Libraries/Race/Source/PauseMenu.h"
#include "Libraries/Race/Source/GameManager.h"

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowResultsGrandPrix : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowResultsGrandPrix(); // 0x00705150
    virtual void OnLoadResources() override; // 0x00827E10
    virtual void OnEnter() override; // 0x00824210
    virtual void OnUpdate() override; // 0x00824400
    virtual void OnExit() override; // 0x00824920

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    GameState_ShowResultsGrandPrix() {}  // 0x00704910

    int m_step; // +0x18
    unsigned int m_focus; // +0x1C
    CSizedStringGen * m_texts[30]; // +0x20
    StateTimer m_timer; // +0x98
    int m_tapRequest; // +0xA4
};

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowResultsSingleRace : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowResultsSingleRace(); // 0x00705150
    virtual void OnLoadResources() override; // 0x00824B80
    virtual void OnEnter() override; // 0x00825BF0
    virtual void OnUpdate() override; // 0x00825DB0
    virtual void OnExit() override; // 0x00826340

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    GameState_ShowResultsSingleRace() {}  // 0x007049A0

    int m_step; // +0x18
    unsigned int m_focus; // +0x1C
    CSizedStringGen * m_texts[20]; // +0x20
    StateTimer m_timer; // +0x70
    int m_tapRequest; // +0x7C
};

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowResultsTimeAttack : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowResultsTimeAttack(); // 0x00705150
    virtual void OnLoadResources() override; // 0x00826730
    virtual void OnEnter() override; // 0x008264F0
    virtual void OnUpdate() override; // 0x008267E0
    virtual void OnExit() override; // 0x008271F0

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    GameState_ShowResultsTimeAttack() {}  // 0x007049E0

    int m_step; // +0x18
    unsigned int m_focus; // +0x1C
    CSizedStringGen * m_texts[20]; // +0x20
    CSizedStringGen * m_pTrackNameText; // +0x70
    CSizedStringGen * m_pBestTimeText; // +0x74
    CSizedStringGen * m_pNewBestTimeText; // +0x78
    StateTimer m_timer; // +0x7C
    int m_newBest; // +0x88
    int m_showOnline; // +0x8C
    int m_tableSize; // +0x90
    int m_board; // +0x94
    int m_firstRead; // +0x98
    int m_tapRequest; // +0x9C
};

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowStandingsGrandPrix : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowStandingsGrandPrix(); // 0x00705150
    virtual void OnLoadResources() override; // 0x00827E10
    virtual void OnEnter() override; // 0x00827C80
    virtual void OnUpdate() override; // 0x00827EC0
    virtual void OnExit() override; // 0x00828400

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    GameState_ShowStandingsGrandPrix() {}  // 0x00704A30

    int m_step; // +0x18
    unsigned int m_focus; // +0x1C
    CSizedStringGen * m_timeTexts[10]; // +0x20
    CSizedStringGen * m_pointsTexts[10]; // +0x48
    CSizedStringGen * m_nameTexts[10]; // +0x70
    StateTimer m_timer; // +0x98
    int m_tapRequest; // +0xA4
};
