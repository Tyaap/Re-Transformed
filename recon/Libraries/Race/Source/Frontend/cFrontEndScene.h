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
		kSound_TileLargeOn = 10,
		kSound_TileLargeOff = 11,
		kSound_TileSmall = 12,
		kSound_TileSmallB = 13,  // Play_FE_Tile_Small again
		kSound_LogoMain = 14,
		kSound_LogoSpindown = 15,
		kSound_NavAlt = 16,
		kSound_NavTicker = 17,
		kSound_BlueBoxOpen = 18,
		kSound_BlueBoxClose = 19,
		kSound_LargePaneOn = 20,
		kSound_LargePaneOff = 21,
		kSound_SmallPaneOn = 22,
		kSound_SmallPaneOff = 23,
		kSound_TextInsideBoxesMove = 24,
		kSound_XPLevelAward = 25,
		kSound_XPProgressBar = 26,
		kSound_TrackCharacterTitleOn = 27,
		kSound_Coin = 28,
		kSound_DRCAttention = 29,
		kSound_FruitMachineAppear = 30,
		kSound_FruitMachineWin = 31,
		kSound_FruitMachineLose = 32,
		kSound_FruitMachineSpin = 33,
		kSound_FruitMachineStop01 = 34,
		kSound_FruitMachineStop02 = 35,
		kSound_FruitMachineStop03 = 36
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

	static void PlaySound(int, OutputRouting);  // 0x00721870
	static void StopSound(int, OutputRouting);  // 0x007218A0
	void NextState();  // 0x007218D0

	int m_state; // +0x8
	int m_preUpdateStep; // +0xC
	int m_updateStep; // +0x10
	int m_postUpdateStep; // +0x14
	unsigned char m_paused; // +0x18
};

// a scene's idle time before its prompt
const float kIdlePromptTime = 30.0f;
