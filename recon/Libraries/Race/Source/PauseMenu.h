#pragma once
#include "PauseMenuCallback.h"
#include "PauseMenuOption.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

#include "SeCore/Common/SeCallback.h"

class cVerticalMenuHelper;

// base IMouseMenu at +0x4
// Guessed: the names (behaviour). The step of a pause menu in m_state; the .cpp had two const lists of it (kState_* and kMenuState_*) that named 1 Hibernating / Opening and 5 Closing / Reopen; 5 is stored by GoBack, 7 ends the pause; no code stores or tests 0.
enum PauseMenuState
{
    PauseMenuState_Opening = 1,  // Init / Hibernate / Awaken; the update opens it
    PauseMenuState_WrapTop = 2,  // the highlight wraps to the top
    PauseMenuState_WrapBottom = 3,  // and to the bottom
    PauseMenuState_Open = 4,  // takes input
    PauseMenuState_GoingBack = 5,  // GoBack; the update re-inits the parent menu
    PauseMenuState_SubMenu = 6,  // the update inits the selected sub menu
    PauseMenuState_Closing = 7,  // the update ends the pause
    PauseMenuState_Confirming = 8,
};

class PauseMenu : public ITouchMenu, public IMouseMenu
{
public:
    virtual ~PauseMenu(); // 0x00726350
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00728A30
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x007241A0
    virtual void TouchMenu_SelectionChanged(unsigned int) override; // 0x00725370
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override; // 0x007286D0
    virtual void TouchMenu_Progress() override; // 0x00723D20

    virtual void MouseMenu_AreaPressed(unsigned int) override;
    virtual void MouseMenu_AreaReleased(unsigned int) override;
    virtual void MouseMenu_ValueChanged(unsigned int, unsigned int) override;
    virtual void MouseMenu_Progress() override;
    unsigned int GetTextHash(unsigned int) const;  // the text hash of an option, or the hash of DUMMY past the end

    PauseMenu();  // 0x00723570
    void ChangeOptionValue(unsigned int, unsigned int);  // 0x00723700
    void AddOption(unsigned int, PauseMenu*, unsigned int);  // 0x007237D0
    void AddOption(PauseMenuCallback, unsigned int, unsigned int, PauseMenuOptionType, unsigned int);  // 0x007238B0
    PauseMenuCallback GetCallback(unsigned int) const;  // 0x00723990
    int GetType(unsigned int) const;  // 0x007239F0
    PauseMenu * GetSubMenu(unsigned int) const;  // 0x00723A30
    const PauseMenuOption * GetOption(unsigned int) const;  // 0x00723AA0 [callgraph3]
    const PauseMenuOption * GetOptionFromHash(unsigned int) const;  // 0x00723AD0
    bool UpdateTiltCalibration();  // 0x00723B60
    void CallExit(unsigned int);  // 0x00723C40
    void HideOption(unsigned int);  // 0x00723CA0
    void Hibernate();  // 0x00723CE0
    void SetHelperText(unsigned int);  // 0x00723DB0
    // ~PauseMenu();  // 0x00725120
    unsigned int GetValue(unsigned int) const;  // 0x007251D0
    void GoBack(unsigned int);  // 0x00725290
    void Init(PauseHandler*, PauseMenu*, bool, bool, bool, int);  // 0x00726390
    void Awaken();  // 0x00726830
    void HandlePopupCallback(int);  // 0x00727C50 [callers2]
    void Callback(unsigned int, unsigned int);  // 0x00727D50
    void Update();  // 0x00727F20

    char m_unknown8[0x38];
    int m_tiltCalibrating; // +0x40
    int m_tiltPressed; // +0x44
    int m_tiltChoice; // +0x48
    char m_unknown4C[0x4];
    PauseMenuOption m_options[11]; // +0x50
    unsigned int m_numOptions; // +0x2B8
    unsigned int m_selected; // +0x2BC
    unsigned int m_firstTouchObject; // +0x2C0
    int m_pendingConfirm; // +0x2C4
    int m_saveOnRelease; // +0x2C8
    int m_primaryGoesBack; // +0x2CC
    int m_hibernating; // +0x2D0
    int m_canUnpause; // +0x2D4
    int m_goingBack; // +0x2D8
    ::cVerticalMenuHelper * m_pMenuHelper; // +0x2DC
    PauseHandler * m_pHandler; // +0x2E0
    PauseMenu * m_pParentMenu; // +0x2E4
    PauseMenuHook m_initCallback; // +0x2E8
    PauseMenuHook m_exitCallback; // +0x2F8
    PauseMenuState m_state; // +0x308
    float m_repeatDelay; // +0x30C
    float m_repeatTime; // +0x310
    float m_repeatLimit; // +0x314
    int m_isSubMenu; // +0x318
    char m_unknown31C[0x4]; // up to the class size 0x320
};
