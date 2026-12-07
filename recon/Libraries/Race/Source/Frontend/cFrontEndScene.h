#pragma once
#include "Libraries/Race/Source/RacingGame/OutputRouting.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

// base IMouseMenu at +0x4
class cFrontEndScene : public ITouchMenu, public IMouseMenu
{
public:
    // Guessed: the names (the call cFrontEndManager::Update makes in each). The scene's life state, in m_state:
    // Start (the first PreUpdate) and PreUpdate, Update, PostUpdate, and Finish (Finish, then the scene is
    // deleted); NextState steps it.
    enum
    {
        kSceneState_Start = 0,
        kSceneState_PreUpdate = 1,
        kSceneState_Update = 2,
        kSceneState_PostUpdate = 3,
        kSceneState_Finish = 4
    };

    // Guessed: the name. m_updateStep while the scene waits on a pop-up's answer: the scene posts a PopUpManager
    // request and sets it; the pop-up callbacks act only while the scene is in it
    enum
    {
        kStep_PopUp = 10
    };

    // Guessed: the enum (the names follow the Wwise events of g_FrontEndSoundPlayEvents)
    enum
    {
        kSound_Error = 0,
        kSound_Extra = 1,
        kSound_Navigate = 2,
        kSound_Pause = 3,
        kSound_Select = 4,
        kSound_Unpause = 5,
        kSound_Lap = 6,
        kSound_LapFinal = 7,
        kSound_RaceFinishSplash = 8,
        kSound_Back = 9,
        kSound_TileLargeOn = 0xA,
        kSound_TileLargeOff = 0xB,
        kSound_TileSmall = 0xC,
        kSound_TileSmallB = 0xD,  // Play_FE_Tile_Small again
        kSound_LogoMain = 0xE,
        kSound_LogoSpindown = 0xF,
        kSound_NavAlt = 0x10,
        kSound_NavTicker = 0x11,
        kSound_BlueBoxOpen = 0x12,
        kSound_BlueBoxClose = 0x13,
        kSound_LargePaneOn = 0x14,
        kSound_LargePaneOff = 0x15,
        kSound_SmallPaneOn = 0x16,
        kSound_SmallPaneOff = 0x17,
        kSound_TextInsideBoxesMove = 0x18,
        kSound_XPLevelAward = 0x19,
        kSound_XPProgressBar = 0x1A,
        kSound_TrackCharacterTitleOn = 0x1B,
        kSound_Coin = 0x1C,
        kSound_DRCAttention = 0x1D,
        kSound_FruitMachineAppear = 0x1E,
        kSound_FruitMachineWin = 0x1F,
        kSound_FruitMachineLose = 0x20,
        kSound_FruitMachineSpin = 0x21,
        kSound_FruitMachineStop01 = 0x22,
        kSound_FruitMachineStop02 = 0x23,
        kSound_FruitMachineStop03 = 0x24
    };

    virtual void PreUpdate(); // 0x00754DE0
    virtual void Update(); // 0x00754DE0
    virtual void PostUpdate(); // 0x00754DE0
    virtual void ClearData() {} // 0x0075B850
    virtual void Finish() = 0; // 0x00000000
    virtual void RenderDebug() {} // 0x0075B850
    virtual void AfterUpdate() {} // 0x0075B850

    cFrontEndScene() : m_state(0), m_preUpdateStep(0), m_updateStep(0), m_postUpdateStep(0), m_paused(0) {}  // the fields are zeroed.
    virtual void MouseMenu_AreaPressed(unsigned int) override;
    virtual void MouseMenu_AreaReleasedOutside(unsigned int) override;
    virtual void MouseMenu_AreaRollOver(unsigned int) override;
    virtual void MouseMenu_AreaRollOff(unsigned int) override;
    virtual void MouseMenu_SelectionChanged(unsigned int) override;
    virtual void MouseMenu_ValueChanged(unsigned int, unsigned int) override;
    virtual void MouseMenu_Progress() override;
    virtual void MouseMenu_AreaClicked(unsigned int) override;

    // ~cFrontEndScene();  // 0x00706690
    static void PlaySound(int, OutputRouting);  // 0x00721870 [callgraph3]
    static void StopSound(int, OutputRouting);  // 0x007218A0 [scored]
    void NextState();  // 0x007218D0 [callgraph3]

    int m_state; // +0x8
    int m_preUpdateStep; // +0xC
    int m_updateStep; // +0x10
    int m_postUpdateStep; // +0x14
    unsigned char m_paused; // +0x18
};

// a scene's idle time before its prompt
const float kIdlePromptTime = 30.0f;
