#pragma once
#include "vector"
#include "cFrontEndScene.h"

class CSizedStringGen;
class PPEventInfo;

class cLobbyVote : public ::cFrontEndScene
{
public:
    virtual ~cLobbyVote(); // 0x00870180
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086F7A0
    virtual void PreUpdate() override; // 0x00871AA0
    virtual void Update() override; // 0x00871E40
    virtual void PostUpdate() override; // 0x0086F7F0
    virtual void ClearData() override; // 0x0086F950
    virtual void Finish() override; // 0x0086FCF0

    cLobbyVote();
    static unsigned int m_uiSelectedPos[5];  // 0x00C52C98

    void Setup3dScene();  // 0x0086F9A0
    void UpdateVotes();  // 0x0086FA50
    void OverrideInfo();  // 0x0086FE20
    // ~cLobbyVote();  // 0x00870090
    void SortOutHighlighters(bool);  // 0x008701C0
    void Navigate(unsigned int, unsigned int);  // 0x00871580

    unsigned char m_networkFailed; // +0x1C
    bool m_quit; // +0x1D
    int m_votes[5]; // +0x20
    char m_positionNames[5][100]; // +0x34
    char m_highlighterNames[5][100]; // +0x228
    ::std::vector<PPEventInfo * > m_events; // +0x41C
    CSizedStringGen * m_countTexts[3]; // +0x42C
    char m_unknown438[0x4];
    int m_voting; // +0x43C
};
