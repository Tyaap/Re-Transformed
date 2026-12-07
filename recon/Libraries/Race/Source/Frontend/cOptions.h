#pragma once
#include "cFrontEndScene.h"

class cOptions : public ::cFrontEndScene
{
public:
    virtual ~cOptions(); // 0x007565D0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x008C6930
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override; // 0x008C6960
    virtual void TouchMenu_Progress() override; // 0x008C6910
    virtual void PreUpdate() override; // 0x008C61D0
    virtual void Update() override; // 0x008C6470
    virtual void PostUpdate() override; // 0x008C6680
    virtual void ClearData() override; // 0x008C6730
    virtual void Finish() override; // 0x008C6770

    static unsigned int m_uiSelectedPos;  // 0x00C567E0

    cOptions();  // 0x008C61A0 [vtable-ref]

    bool m_leavingBackwards; // +0x1C
    char m_pad1D[0x3];
    char m_unknown20[0x50]; // up to the class size 0x70
};
