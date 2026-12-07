#pragma once
#include "cTouchMenuHelper.h"
#include "vector"
#include "cFrontEndScene.h"

class CSizedStringGen;
class PPEventInfo;
class TrackInfo;

class cLobby : public ::cFrontEndScene
{
public:
    virtual ~cLobby(); // 0x00840C90
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008436C0
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008401C0
    virtual void TouchMenu_Progress() override; // 0x00840230
    virtual void PreUpdate() override; // 0x00841180
    virtual void Update() override; // 0x00842E70
    virtual void PostUpdate() override; // 0x00840260
    virtual void ClearData() override; // 0x00840900
    virtual void Finish() override; // 0x00840950

    static PPEventInfo *m_PartyPlayEvent;  // 0x00C519F8
    static bool m_bBeenToCharSelect;  // 0x00C51A05
    static ::std::vector<PPEventInfo * > m_MatchMakingPlayList;  // 0x00C51A58
    static bool m_bFromLobby;  // 0x00C51A04
    static unsigned int m_uiSelectedPos;  // 0x00C51A00

    cLobby();  // 0x0083FD20
    // ~cLobby();  // 0x0083FF10
    void ChangeLobbyText(unsigned int, ...);  // 0x0083FFC0
    void HideLobbyText();  // 0x00840190 [callgraph2]
    void SortPlayersBySessionScore();  // 0x008403D0
    unsigned int GetSortedPlayerId(unsigned int);  // 0x00840500 [callgraph3]
    void HidePlayersDetails(unsigned int);  // 0x00840520
    void HandleSelectingPlayers(unsigned int);  // 0x00840680
    void SortOutButtonBar();  // 0x00840CD0
    void HideAllPlayersDetails();  // 0x00841120
    void UpdateLobbyTextAreas();  // 0x008416E0
    void OverrideInfo();  // 0x00841AC0
    void OverridePlayers();  // 0x00842150
    void GenerateNextPlayListIndexes();  // 0x00842B10
    void TouchMenu_AreaPressed_Body();  // 0x008436C7

    unsigned char m_toMainMenu; // +0x1C
    bool m_quit; // +0x1D
    unsigned char m_toModeSelect; // +0x1E
    unsigned char m_toCharacterSelect; // +0x1F
    unsigned int m_popupSelection; // +0x20
    unsigned int m_sorted[10]; // +0x24
    CSizedStringGen * m_gamertagTexts[10]; // +0x4C
    CSizedStringGen * m_scoreTexts[10]; // +0x74
    CSizedStringGen * m_pLobbyText; // +0x9C
    unsigned char m_playlistPicked; // +0xA0
    char m_measuredText; // +0xA1
    char m_unknownA2[0xFF];
    char m_text; // +0x1A1
    char m_pad1A2[0x2];
    char m_unknown1A4[0x100];
    unsigned int m_glyphButtons[8]; // +0x2A4
    int m_glyphPositions[8]; // +0x2C4
    int m_glyphCount; // +0x2E4
    ::cTouchMenuHelper m_touchHelper; // +0x2E8
};

extern unsigned int g_LobbyRecentTracks[3];                                   // 0x00C51A0C
extern TrackInfo* g_PartyPlaySelectedTrack;                              // 0x00C519FC  the chosen track record
