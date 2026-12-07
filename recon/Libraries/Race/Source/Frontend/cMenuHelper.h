#pragma once
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

class CSizedStringGen;
class cMouseMenuHelper;
class cTouchAreaList;
class cTouchMenuHelper;

// base IMouseMenu at +0x4
class cMenuHelper : public ITouchMenu, public IMouseMenu
{
public:
    virtual ~cMenuHelper(); // 0x0074DA90
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0074D7B0
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x0074D7C0

    virtual void MouseMenu_AreaClicked(unsigned int);  // 0x0074D850 (IMouseMenu slot 4, this at +0x4)
    virtual void MouseMenu_AreaHover(unsigned int, unsigned int);  // 0x0074D800 (IMouseMenu slot 5, this at +0x4)
    virtual void MouseMenu_AreaRollOver(unsigned int);  // 0x0074D7F0 (IMouseMenu slot 6, this at +0x4)
    cMenuHelper();

    static void SetDetails(::cMenuHelper*, int, ...);  // 0x0074CDB0
    void HideExtraButtonText();  // 0x0074D3A0
    bool HasMenuHelperAnimFinished();  // 0x0074D3D0 [callgraph2]
    void SetHighlighter(unsigned int, bool, bool, bool);  // 0x0074D400
    void SetHighlighterTouch(unsigned int);  // 0x0074D590
    void TriggerOff(bool);  // 0x0074D610
    void Kill();  // 0x0074D780
    unsigned int UpdateTouchpad();  // 0x0074D870
    // cMenuHelper();  // 0x0074D890
    // ~cMenuHelper();  // 0x0074DA00
    void TriggerOn();  // 0x0074DAD0 [callgraph3]

    unsigned int m_selected; // +0x8
    unsigned char m_pressed; // +0xC
    CSizedStringGen * m_titleTexts[4]; // +0x10
    unsigned int m_count; // +0x20
    SlSingleTouchTracker m_tracker; // +0x24
    ITouchMenu * m_pTouchListener; // +0x5C
    IMouseMenu * m_pMouseListener; // +0x60
    ::cTouchMenuHelper * m_pTouchHelper; // +0x64
    ::cMouseMenuHelper * m_pMouseHelper; // +0x68
    ::cTouchAreaList * m_pAreas; // +0x6C
    CSizedStringGen * m_pExtraText; // +0x70
};
