// The class has no constructor of its own: StateBase::Create (case 0xD) allocates 0x24 bytes and stores the
// vtable and zeroes the members.
// Note: OnEnter leaves the state at PodiumSequenceState_Leave (scene created) or PodiumSequenceState_LeaveNoScene, so the button-bar
// states 0..2 of OnUpdate are not reached from the code of this class alone.
// Identifiers that are not from the matched symbols are descriptive guesses: m_state, m_focus, the
// kState_* / kStateID_* names, the k* constants, s_podiumSceneHelper, the g_* globals and all locals.
// m_timer is a StateTimer; its duration is only ever set to 6.0f here; its meaning is not known.

#include "GameState_ShowPodiumSequence.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper s_podiumSceneHelper;                              // 0x00C4F358  only used by this file

namespace
{
	const float kDisplayTime = 6.0f;
}

void GameState_ShowPodiumSequence::OnEnter()
{
	CaptureFocus(m_focus);

	m_timer.m_fLimit = kDisplayTime;
	m_timer.m_fDuration = kDisplayTime;
	m_timer.m_fElapsed = 0.0f;
	m_state = PodiumSequenceState_LeaveNoScene;

	if (s_podiumSceneHelper.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		// the variable part is (button glyph, text hash) pairs ended by 0
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_state = PodiumSequenceState_Leave;
	}
}

void GameState_ShowPodiumSequence::OnUpdate()
{
	m_timer.m_fElapsed += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;

	if (GetSceneManager() == 0 && m_state != PodiumSequenceState_LeaveNoScene)
	{
		return;
	}

	switch (m_state)
	{
	case PodiumSequenceState_ButtonBarIn:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_state = PodiumSequenceState_Showing;
		}
		break;

	case PodiumSequenceState_Showing:
		if (m_timer.m_fElapsed >= m_timer.m_fLimit || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1))
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			m_state = PodiumSequenceState_ButtonBarOut;
		}
		break;

	case PodiumSequenceState_ButtonBarOut:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_state = PodiumSequenceState_Leave;
		}
		break;

	case PodiumSequenceState_Leave:
	case PodiumSequenceState_LeaveNoScene:
		Goto(StateID_ShowRewardEarned);
		break;
	}
}

void GameState_ShowPodiumSequence::OnExit()
{
	s_podiumSceneHelper.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	ReleaseFocus(m_focus);
}
