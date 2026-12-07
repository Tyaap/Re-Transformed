#pragma once
#include "cFrontEndScene.h"

class cPartyPlayGameModeSelect : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayGameModeSelect() {} // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00749D60
    virtual void PreUpdate() override; // 0x00749580
    virtual void Update() override; // 0x00749820
    virtual void PostUpdate() override; // 0x00749410
    virtual void ClearData() override; // 0x00748FB0
    virtual void Finish() override; // 0x00748430

    static bool m_bModeIsMinigame;  // 0x00BE0190
    static unsigned int m_uiModeSelectedHash;  // 0x00BE018C
    static unsigned int m_uiSelectedPos;  // 0x00BE0188

    cPartyPlayGameModeSelect();  // 0x007483A0 [vtable-ref]
    static void QuitPopupCallback(void*, int);  // 0x007483E0
    void PlayGameModeSelectAudio();  // 0x00748410
    void OverrideInfo();  // 0x00748560
    void MarkAsOld();  // 0x00748CF0
    void Navigate(unsigned int);  // 0x00749000

    bool m_goBack; // +0x1C
    unsigned char m_unlocked[8]; // +0x1D
    char m_pad25[0x3];
    char m_unknown28[0x4]; // up to the class size 0x2C
};

extern int g_PartyPlayGameModeSelect_customEventCounter;                               // 0x00C51A08  the matchmaking rounds played since the list rotated
