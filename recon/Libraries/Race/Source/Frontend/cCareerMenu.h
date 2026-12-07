#pragma once
#include "cFrontEndScene.h"

class cCareerMenu : public ::cFrontEndScene
{
public:
    virtual ~cCareerMenu(); // 0x007565D0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x008C6CD0
    virtual void TouchMenu_Progress() override; // 0x008C6CC0
    virtual void PreUpdate() override; // 0x008C7070
    virtual void Update() override; // 0x008C6E10
    virtual void PostUpdate() override; // 0x008C69C0
    virtual void ClearData() override; // 0x008C6AA0
    virtual void Finish() override; // 0x008C6AE0

    static unsigned int m_uiSelectedPos;  // 0x00C56890

    cCareerMenu();  // 0x008C6980 [vtable-ref]
    void AnnounceSelection();  // 0x008C6D30

    bool m_leavingBackwards; // +0x1C
    float m_idleTime; // +0x20
    char m_progressRequested; // +0x24
};
