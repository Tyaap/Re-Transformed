#include "GameInfo.h"
#include "GameState_ShowInstructions.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kDisplayTime = 2.0f;
}

void GameState_ShowInstructions::OnEnter()
{
	if (RaceHandler::m_pCurrentGame->m_showInstructions == 0)
	{
		Goto(StateID_ShowGrid);
	}
	m_timer.m_fLimit = kDisplayTime;
	m_timer.m_fDuration = 2.0f;
	m_timer.m_fElapsed = 0.0f;
}

void GameState_ShowInstructions::OnUpdate()
{
	m_timer.m_fElapsed += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;

	if (RaceHandler::m_pCurrentGame->m_showInstructions == 0)
	{
		if (!(m_timer.m_fLimit <= m_timer.m_fElapsed))
		{
			return;
		}
	}
	Goto(StateID_ShowGrid);
}