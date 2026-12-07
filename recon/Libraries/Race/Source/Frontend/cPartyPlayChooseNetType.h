#pragma once
#include "cFrontEndScene.h"

class cPartyPlayChooseNetType : public ::cFrontEndScene
{
public:
    virtual ~cPartyPlayChooseNetType(); // 0x007565D0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x00706D00
    virtual void TouchMenu_Progress() override; // 0x00706CD0
    virtual void PreUpdate() override; // 0x00706730
    virtual void Update() override; // 0x00706990
    virtual void PostUpdate() override; // 0x00706D50
    virtual void ClearData() override; // 0x008C6AA0
    virtual void Finish() override; // 0x00706E30

    // m_uiSelectedPos: the menu item. Guessed: the names.
    enum
    {
        kNetType_Local = 0,
        kNetType_Online = 1
    };

    static bool m_bIsLAN;  // 0x00BD143C
    static bool m_bIsLocal;  // 0x00BD143D
    static unsigned int m_uiSelectedPos;  // 0x00BD1438

    cPartyPlayChooseNetType();  // 0x00706700 [vtable-ref]

    bool m_leavingBackwards; // +0x1C
};

void FrontEnd_ClosePopupCallback(void* data, int);  // 0x00706980
