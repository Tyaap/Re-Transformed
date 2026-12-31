#pragma once
#include "StateID.h"
#include "CameoBehaviourStaticFidget.h"
#include "ResourceList.h"
#include "GameStatePlayGame.h"
#include "ErrorHandlingManager.h"
#include "SeCore/Common/SeCallback.h"
#include "GameManager.h"
#include "AnimSequenceManager.h"

class Message;
class StateMachine;

class StateMachine
{
public:
	virtual ~StateMachine(); // 0x00705460
	virtual void OnUpdate(); // 0x007054D0
	virtual void OnSynchronisedUpdate(); // 0x00704BE0
	virtual void OnRender(); // 0x00704C00
	virtual void OnMsg(Message* message); // 0x00705500

	StateMachine();  // 0x00704B80
	void SetDebugName(const char* name);  // 0x00704BC0
	StateBase* FindState(StateID id) const;  // 0x00704C20
	void FlushXLevels(unsigned int levels);  // 0x00704C50
	void FlushToDepth(unsigned int depth);  // 0x00704CC0
	void FlushToState(StateID id);  // 0x00704D30
	void Flush();  // 0x00705270
	void ProcessStateChanges();  // 0x00705310
	StateBase* ReqGoto(StateID id);  // 0x00706620

	char m_name[32]; // +0x4
	void* m_pOwnerObject; // +0x24
	StateBase* m_pCurrent; // +0x28
	int m_depth; // +0x2C
	unsigned int m_flags; // +0x30
	unsigned char m_unknown34; // +0x34
	StateBase* m_pPending; // +0x38
	StateID m_flushToState; // +0x3C
	unsigned int m_flushLevels; // +0x40
	unsigned int m_updateTime; // +0x44
	StateMachine* m_pNext; // +0x48
	static StateMachine* ms_pStateMachines;  // 0x00BD13F0
};

class CameoBehaviourStaticFidgetFacePlayer : public CameoBehaviourStaticFidget
{
public:
	// the fidget entered, facing the player
	virtual void OnEnter() override // 0x00704B50
	{
		CameoBehaviourStaticFidget::OnEnter();
		m_visibilityDone = 1;
	}

	CameoBehaviourStaticFidgetFacePlayer() {}  // 0x00704B30
};

class GameState_ManageRaceEnd : public GameState_PlayGame
{
public:
	virtual void OnEnter() override; // 0x0082B9C0
	virtual void OnUpdate() override; // 0x0082BC70
	virtual void OnExit() override; // 0x0082BAE0

	// the resources go with their member
	GameState_ManageRaceEnd()  // 0x00704EF0
		: m_unknown28(0.0f), m_timer(0.0f), m_unknown30(0.0f)
	{
	}
	void WaitForFinishersOnUpdate();  // 0x0082BA00
	void StopGameMusic();  // 0x0082BAC0
	static void Hide(unsigned int viewport);  // 0x0082BBE0
	static void Show(unsigned int viewport);  // 0x0082BBF0

	int m_step; // +0x24
	float m_unknown28; // +0x28
	float m_timer; // +0x2C
	float m_unknown30; // +0x30
	char m_unknown34[0x4];
	ResourceList m_resources; // +0x38
	float m_resultsRequestTimer; // +0x3C
	unsigned char m_sceneReady; // +0x40
	unsigned char m_postRaceDone; // +0x41
};

class CSizedStringGen;

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowFinalOptionsMenu : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
	virtual void OnEnter() override; // 0x00829000
	virtual void OnUpdate() override; // 0x00828600
	virtual void OnExit() override; // 0x00828F20

	virtual void TouchMenu_SelectionChanged(unsigned int) override;
	virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) override;
	virtual void TouchMenu_Progress() override;
	virtual void MouseMenu_SelectionChanged(unsigned int) override;
	virtual void MouseMenu_Progress() override;

	GameState_ShowFinalOptionsMenu() {}  // 0x00704A80

	int m_step; // +0x18
	int m_numItems; // +0x1C
	int m_selected; // +0x20
	int m_flag; // +0x24
	unsigned int m_focus; // +0x28
	CSizedStringGen* m_pTexts[4]; // +0x2C
	ResourceList m_resources; // +0x3C
};

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowPreGameSequence : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
	virtual void OnLoadResources() override; // 0x0081D240
	virtual void OnEnter() override; // 0x0081D950
	virtual void OnUpdate() override; // 0x0081DDB0
	virtual void OnSynchronisedUpdate() override; // 0x0081D900
	virtual void OnExit() override; // 0x0081DBC0

	virtual void TouchMenu_AreaReleased(unsigned int) override;
	virtual void MouseMenu_AreaClicked(unsigned int) override;

	GameState_ShowPreGameSequence() {}  // 0x007047A0
	void ShowTrackLogo() const;  // 0x0081CFA0
	void CreateTrackIntroScene();  // 0x0081D100
	void KillLoadingScreen();  // 0x0081D520
	void FlipTrack();  // 0x0081DCF0

	StateTimer m_timer; // +0x18
	char m_sceneCreated; // +0x24
	bool m_loadingKilled; // +0x25
	bool m_introKilled; // +0x26
	char m_skip; // +0x27
	bool m_confirmPlayed; // +0x28
	StateTimer m_mirrorTimer; // +0x2C
	int m_flipsLeft; // +0x38
	int m_startMirror; // +0x3C
	int m_endMirror; // +0x40
	int m_restorePolling; // +0x44
	ResourceList m_resources; // +0x48
};

class GameState_ShowTopThree : public StateBase
{
public:
	virtual void OnEnter() override; // 0x0082C2D0
	virtual void OnUpdate() override; // 0x0082C2E0

	// the three floats cleared, the animation sequences made
	GameState_ShowTopThree() : m_unknown14(0.0f), m_timer(0.0f), m_displayTime(0.0f) {}  // 0x00705550

	int m_state; // +0x10
	float m_unknown14; // +0x14
	float m_timer; // +0x18
	float m_displayTime; // +0x1C
	char m_unknown20[0x10];
	AnimSequenceManager m_animSequence; // +0x30
	CSizedStringGen* m_pNameString; // +0x1C0
};
