#pragma once
#include "SeCore/Common/SePtr.h"
#include "cFrontEndScene.h"

class SeNodeBase;

class cTitleScreen : public ::cFrontEndScene
{
public:
    virtual ~cTitleScreen(); // 0x00754C30
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x00754BD0
    virtual void PreUpdate() override; // 0x00753A50
    virtual void Update() override; // 0x007544D0
    virtual void PostUpdate() override; // 0x00753280
    virtual void Finish() override; // 0x007538A0

    void SignIn();  // 0x00753200
    static bool m_bFirstTime;  // 0x00B7D4A0

    void InviteStart();  // 0x00753190 [fp-callees]
    // SignIn();  // 0x00753200
    void SelectInputDevice(unsigned int);  // 0x007542A0
    cTitleScreen();  // 0x00754350 [scored]

    int m_unknown1C; // +0x1C
    SePtr<SeNodeBase > m_node; // +0x20
    float m_time; // +0x28
    float m_unknown2C; // +0x2C
    int m_unknown30; // +0x30
    unsigned char m_byTap; // +0x34
    unsigned char m_toLobby; // +0x35
    unsigned char m_partyPlay; // +0x36
    unsigned char m_quitAsked; // +0x37
    float m_netTime; // +0x38
};
