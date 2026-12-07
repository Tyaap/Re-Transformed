#pragma once
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

class cMouseMenuHelper;
class cTouchAreaList;
class cTouchMenuHelper;

// base IMouseMenu at +0x4
class cVerticalMenuHelper : public ITouchMenu, public IMouseMenu
{
public:
    virtual ~cVerticalMenuHelper(); // 0x0074CA90
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0074B2D0
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x0074B430
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override; // 0x0074B4E0

    virtual void MouseMenu_AreaClicked(unsigned int);  // 0x0074B660 (IMouseMenu slot 4, this at +0x4)
    virtual void MouseMenu_AreaRollOver(unsigned int);  // 0x0074B5D0 (IMouseMenu slot 6, this at +0x4)
    virtual void MouseMenu_ValueChanged(unsigned int, unsigned int);  // 0x0074B990 (IMouseMenu slot 9, this at +0x4)
    cVerticalMenuHelper();

    void SetThreeOptionText(unsigned int, unsigned int, unsigned int);  // 0x00749E50
    void HideRow(unsigned int);  // 0x00749E80
    void ShowRow(unsigned int);  // 0x00749F70
    unsigned int GetNextVisibleRow(unsigned int);  // 0x0074A270
    unsigned int GetPreviousVisibleRow(unsigned int);  // 0x0074A330
    bool HasVerticalMenuHelperAnimFinished();  // 0x0074A3F0 [callgraph3]
    void SetHighlighter(unsigned int, bool, bool, bool, bool, bool);  // 0x0074A490
    void SetHighlighterTouch(unsigned int);  // 0x0074A9D0
    void MoveSlider(unsigned int, unsigned int);  // 0x0074AA70 [callgraph2]
    void MoveToggle(unsigned int);  // 0x0074AC00
    void MoveToggle(unsigned int, unsigned int);  // 0x0074ACC0
    void SetThreeOptionValue(unsigned int, unsigned int, bool);  // 0x0074ACE0
    void StepThreeOption(unsigned int, bool, bool);  // 0x0074AE80
    void TriggerOff(bool, bool, bool);  // 0x0074AED0
    void Kill();  // 0x0074B270 [callgraph3]
    unsigned int UpdateTouchpad();  // 0x0074B5A0 [callgraph3]
    // cVerticalMenuHelper();  // 0x0074B7F0
    // ~cVerticalMenuHelper();  // 0x0074B9C0
    static void SetDetails(::cVerticalMenuHelper*, unsigned int, bool, unsigned int, unsigned int, int, int, ...);  // 0x0074BA60
    void SetOption(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x0074C2E0
    static void SetThreeOptionTexts(::cVerticalMenuHelper*, int, ...);  // 0x0074C8F0
    void TriggerOn(bool, bool);  // 0x0074CAD0 [callgraph3]

    unsigned int m_selected; // +0x8
    char m_sceneName[40]; // +0xC
    unsigned char m_small; // +0x34
    unsigned char m_backer; // +0x35
    int m_position; // +0x38
    unsigned int m_textScene; // +0x3C
    int m_count; // +0x40
    int m_types[10]; // +0x44
    int m_values[10]; // +0x6C
    CSizedStringGen * m_valueTexts[10]; // +0x94
    CSizedStringGen * m_labelTexts[10]; // +0xBC
    unsigned int m_optionTexts[10][4]; // +0xE4
    SlSingleTouchTracker m_tracker; // +0x184
    ITouchMenu * m_pTouchListener; // +0x1BC
    IMouseMenu * m_pMouseListener; // +0x1C0
    char m_unknown1C4[0x4];
    ::cTouchMenuHelper * m_pTouchHelper; // +0x1C8
    unsigned char m_pressed; // +0x1CC
    ::cTouchAreaList * m_pAreas; // +0x1D0
    ::cMouseMenuHelper * m_pMouseHelper; // +0x1D4
    unsigned char m_shown; // +0x1D8
};
