#pragma once
#include "cFrontEndScene.h"

class CSizedStringGen;

// Guessed: the names (behaviour). The leaderboard read of the match making menu, in m_boardState (names kept from the old file-local consts).
enum cMatchMakingMenuBoardState
{
    cMatchMakingMenuBoardState_Start = 1,
    cMatchMakingMenuBoardState_Reading = 2,
    cMatchMakingMenuBoardState_Done = 3,
    cMatchMakingMenuBoardState_Failed = 4,
};

class cMatchMakingMenu : public ::cFrontEndScene
{
public:
    virtual ~cMatchMakingMenu(); // 0x0085FAD0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00860790
    virtual void PreUpdate() override; // 0x00860000
    virtual void Update() override; // 0x00860DC0
    virtual void PostUpdate() override; // 0x00860990
    virtual void ClearData() override; // 0x0085F620
    virtual void Finish() override; // 0x0085F670

    virtual void MouseMenu_AreaPressed(unsigned int) override {};  // IMouseMenu slot 1 (folded: ret 4)
    virtual void MouseMenu_AreaClicked(unsigned int) override;
    virtual void MouseMenu_AreaRollOver(unsigned int) override;  // 0x008608A0
    static unsigned int m_uiSelectedPos;  // 0x00C52610

    cMatchMakingMenu();  // 0x0085F150
    // ~cMatchMakingMenu();  // 0x0085F450
    void UpdateLeaderboardCache();  // 0x0085F530 [scored]
    void OverrideInfo();  // 0x0085F760
    void StoreLeaderboardStats();  // 0x0085F920
    void UpdateScreenRank();  // 0x0085FA10 [fp-callees]
    void Navigate(unsigned int);  // 0x0085FB10
    void RefreshRank();  // 0x0085FF60
    void LeaderboardUpdate();  // 0x0085FF80 [file-fp]

    bool m_back; // +0x1C
    CSizedStringGen * m_pWins; // +0x20
    CSizedStringGen * m_pGamesPlayed; // +0x24
    CSizedStringGen * m_pRatio; // +0x28
    CSizedStringGen * m_pTopThree; // +0x2C
    CSizedStringGen * m_pRankNumber; // +0x30
    CSizedStringGen * m_pRank; // +0x34
    ::cMatchMakingMenuBoardState m_boardState; // +0x38
    int m_cache[3][5]; // +0x3C
    unsigned int m_entryPos; // +0x78
    unsigned int m_entryPos2; // +0x7C
    int m_board; // +0x80
    int m_toMainMenu; // +0x84
    int m_writing; // +0x88
    int m_readStarted; // +0x8C
    int m_boardsDone; // +0x90
};
