#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeManagerBase.h"
#include <vector>

class SE_RTTI;
class SeAttribute;
class SeMenu;

class RaceApp_FrontEndManager : public SeManagerBase
{
public:
    // Guessed: the names. m_partyState (UpdateParty): idle, choosing a member, confirming its removal.
    enum
    {
        kParty_Idle = 0,
        kParty_Choose = 1,
        kParty_Confirm = 2
    };

    virtual ~RaceApp_FrontEndManager(); // 0x0065F6A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0065BAE0
    virtual void OnDelete() override; // 0x0050CA90
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00689AB0
    virtual void OnRender() override; // 0x0075B850
    virtual void OnUpdate() override; // 0x00661840
    virtual void OnTrigger() override; // 0x0065F180
    virtual void OnStopTrigger() override; // 0x0065F3F0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0065F5A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0065F5A0
    virtual SeManagerBase * GetManager() const override; // 0x0065F5B0
    virtual int GetManagerListVisible() override; // 0x0065F5D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0065F5E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0065F5F0
    virtual int OnOpen() override; // 0x005768C0
    virtual void OnPostManagersInitialised() override; // 0x0065B760
    virtual void OnClose() override; // 0x0075B850
    virtual void OnInitialiseCompleted(); // 0x00661190

    void TriggerFrontEnd();
    void UpdateMenu_RaceSetup();
    void PopulateProfileList();
    void UpdateMenu_SelectCar();
    void PopulateReplayList();
    bool UpdateParty();
    void UpdateMenu_Main();
    static RaceApp_FrontEndManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A418
    static SE_RTTI m_SE_RTTI;  // 0x00E9F8C8
    int GetIndexForTrack(const char* name);  // in line on the PC (no copy)
    int GetIndexForCar(const char* name);  // in line on the PC (no copy)

    // TriggerFrontEnd();  // 0x0065B7C0
    void UpdateMenu_TestSaveLoad();  // 0x0065B8A0
    void OnRaceMode_Unselect(unsigned int);  // 0x0065BA20
    void OnRaceMode_Select(unsigned int);  // 0x0065BBA0
    void GetGameTypeName(unsigned int, char*);  // 0x0065BE40
    void ForceArenaTrack(char*);  // 0x0065BEE0
    void SetupWorldTourEvent(int);  // 0x0065C0F0
    int HandleCursorMovement(int&, int, int, bool, bool, unsigned int);  // 0x0065C6D0
    void UpdateMenu_SelectSpecificPlayer();  // 0x0065CEA0
    // UpdateMenu_SelectCar();  // 0x0065CED0
    void UpdateMenu_SelectTrack();  // 0x0065CF90 [fp-callees]
    void UpdateMenu_SelectGameProfile();  // 0x0065D010
    void UpdateMenu_SelectReplay();  // 0x0065D050
    void UpdateMenu_Cheats();  // 0x0065D1B0
    // UpdateMenu_RaceSetup();  // 0x0065D2A0
    void UpdateMenu_StartGameCountdown();  // 0x0065D3B0 [file-fp]
    // UpdateMenu_Main();  // 0x0065D450
    void UpdateMenu_NetGame();  // 0x0065D9D0
    void UpdateMenu_TestLeaderboards();  // 0x0065E230
    void GetNetworkTypeName(unsigned int, char*, char*);  // 0x0065E810
    // UpdateParty();  // 0x0065EC30
    void LoadConfiguredDemo();  // 0x0065EDD0
    RaceApp_FrontEndManager();  // 0x0065F490
    // ~RaceApp_FrontEndManager();  // 0x0065F600
    void PopulateCarList();  // 0x0065F6E0
    void PopulateTrackList();  // 0x0065FE00
    // PopulateProfileList();  // 0x006602B0
    // PopulateReplayList();  // 0x006603F0
    void UpdateMenu_StartGame();  // 0x00660560

    int m_configuredDemo; // +0xD0
    int m_state; // +0xD4
    int m_stateAfterLoad; // +0xD8
    int m_mainCursor; // +0xDC
    int m_menuCursor; // +0xE0  Guessed name: the cursor of the cheat menu and of the race setup menu
    ::std::vector<SlStringT<char>> m_carList; // +0xE4
    ::std::vector<SlStringT<char>> m_trackList; // +0xF4
    ::std::vector<SlStringT<char>> m_profileList; // +0x104
    ::std::vector<SlStringT<char>> m_replayFiles; // +0x114
    int m_unknown124; // +0x124
    int m_unknown128; // +0x128
    int m_unknown12C; // +0x12C
    int m_onlineState; // +0x130
    int m_netMatchCursor; // +0x134
    int m_netOptionCursor; // +0x138
    int m_netGameType; // +0x13C
    int m_netPlayerMax; // +0x140
    int m_netPrivateMax; // +0x144
    int m_netComMax; // +0x148
    int m_netLobbyCursor; // +0x14C
    int m_netVote; // +0x150
    unsigned int m_networkLocalPlayer; // +0x154
    int m_partyState; // +0x158
    int m_partyCursor; // +0x15C
    int m_partyConfirm; // +0x160
    unsigned int m_partyPad; // +0x164
    float m_countdownTime; // +0x168
    int m_testBoardSize; // +0x16C
    int m_testBoard; // +0x170
    int m_testFilter; // +0x174
    int m_testBoardState; // +0x178
    unsigned int m_testScore; // +0x17C
    int m_setupSaved; // +0x180
    int m_playtestDemo; // +0x184
};
