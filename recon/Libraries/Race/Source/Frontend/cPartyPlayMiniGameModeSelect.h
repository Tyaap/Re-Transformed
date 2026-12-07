#pragma once
#include "cFrontEndScene.h"

class cPartyPlayMiniGameModeSelect : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayMiniGameModeSelect(); // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086F670
    virtual void PreUpdate() override; // 0x0086EA00
    virtual void Update() override; // 0x0086EE40
    virtual void PostUpdate() override; // 0x0086E6C0
    virtual void ClearData() override; // 0x0086E9B0
    virtual void Finish() override; // 0x0086DB60

    static unsigned int m_uiSelectedPos;  // 0x00C52BE8

    cPartyPlayMiniGameModeSelect();  // 0x0086DAF0 [vtable-ref]
    static void QuitPopupCallback(void*, int);  // 0x0086DB30
    void MarkAsOld();  // 0x0086DCE0
    void Navigate(unsigned int);  // 0x0086DE60
    void OverrideInfo();  // 0x0086E290

    unsigned char m_unlocked[8]; // +0x1C
    unsigned char m_present[8]; // +0x24
    char m_unknown2C[0x4];
    bool m_goBack; // +0x30
};
