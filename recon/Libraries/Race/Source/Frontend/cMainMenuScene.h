#pragma once
#include "cFrontEndScene.h"

class cMainMenuScene : public ::cFrontEndScene
{
public:
    virtual ~cMainMenuScene(); // 0x007565D0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x008438B0
    virtual void TouchMenu_Progress() override; // 0x00843880
    virtual void PreUpdate() override; // 0x00844210
    virtual void Update() override; // 0x00843C10
    virtual void PostUpdate() override; // 0x00843900
    virtual void ClearData() override; // 0x008C6AA0
    virtual void Finish() override; // 0x00843A10

    static unsigned int m_uiSelectedPos;  // 0x00C51AD0

    cMainMenuScene();  // 0x00843780 [vtable-ref]

    bool m_leavingBackwards; // +0x1C
    unsigned char m_progressRequested; // +0x1D
    char m_pad1E[0x2];
    char m_unknown20[0x10];
    int m_unknown30; // +0x30
    float m_idleTime; // +0x34
    unsigned int m_viewerAsset; // +0x38
    unsigned char m_signingIn; // +0x3C
};
