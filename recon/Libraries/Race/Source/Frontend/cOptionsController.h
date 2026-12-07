#pragma once
#include "cFrontEndScene.h"

class cOptionsController : public ::cFrontEndScene
{
public:
    // m_padAnimStep (UpdatePadAnim): waiting for the scene, the controller group's ON animation playing, shown
    // (watching the pad's layout), the OFF animation playing before the redraw. Guessed: the names.
    enum
    {
        kPadAnim_Wait = 0,
        kPadAnim_Showing = 1,
        kPadAnim_Shown = 2,
        kPadAnim_Hiding = 3
    };

    virtual ~cOptionsController(); // 0x007565D0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008DDE10
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x008DDC50
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override; // 0x008DE730
    virtual void TouchMenu_Progress() override; // 0x008DDAD0
    virtual void PreUpdate() override; // 0x008DE850
    virtual void Update() override; // 0x008DE230
    virtual void PostUpdate() override; // 0x008DD6C0
    virtual void ClearData() override; // 0x008DD970
    virtual void Finish() override; // 0x008DDA00

    static unsigned int m_uiSelectedPos;  // 0x00C57760

    cOptionsController();  // 0x008DD040 [vtable-ref]
    void ShowControllerScreen(unsigned int);  // 0x008DD110
    static void SetupHeaderAndButtons();  // 0x008DD250
    void SetupMenu();  // 0x008DD330
    void UpdateControlMethod();  // 0x008DD590
    void UpdatePadAnim();  // 0x008DDC80
    void ShowButtonPosition();  // 0x008DDDA0
    void ShowControlRows(int);  // 0x008DDF40

    bool m_back; // +0x1C
    unsigned char m_vibration; // +0x1D
    unsigned char m_invertFlight; // +0x1E
    unsigned char m_tiltOn; // +0x1F
    unsigned char m_invertStunts; // +0x20
    int m_controlType; // +0x24
    unsigned char m_flightAssist; // +0x28
    unsigned char m_advanced; // +0x29
    unsigned int m_steeringAssist; // +0x2C
    unsigned int m_buttonPosition; // +0x30
    unsigned int m_numRows; // +0x34
    int m_padAnimStep; // +0x38
    unsigned int m_layout; // +0x3C
};
