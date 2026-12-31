// OnUpdate passes the frame time to the audio manager's UpdatePlayStartLineBlips.
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "SartTestHooks.h"
#include "GameInfo.h"
#include "GameState_ShowGrid.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "World.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "RaceHandlerScenicCamera.h"
#include "NetworkFEHelpers.h"
#include "GamePause.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const float kMaxShowTime = 15.0f; // Guessed: the name.
	const float kMinShowTime = 2.0f;                    // the grid cameras cannot be skipped before this
}

void GameState_ShowGrid::OnEnter()
{
	RaceHandler::m_eRaceSituation = eRaceSituation_Grid;

	if (RaceHandler::m_pCurrentGame->m_showGrid == 0)
	{
		GotoState(StateID_ShowCountdown);
	}
	else
	{
		RaceHandler::SetFullScreen(!RaceHandler::StartScenicCameras("GridCameras", ::eCameraGroupType_Single, 0));
	}

	m_timer.Start(kMaxShowTime);
}

void GameState_ShowGrid::OnExit()
{
	g_UsePadSlots = 0;
}

void GameState_ShowGrid::OnUpdate()
{
	const float deltaTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed += deltaTime;

	RaceHandler::m_pWorld->m_pAudioManager->UpdatePlayStartLineBlips(deltaTime);

	// a test run (SartTestHooks.h) goes straight to the countdown, as when the track has no grid cameras
	if (RaceHandler::m_CurrentCamera.m_index >= 0 &&
		RaceHandler::m_pTrack->m_pCameraGroup != 0 && !SartTestHooks::AutoRace())
	{
		// the grid cameras are still playing: stay unless the player skips them
		if (!(m_timer.m_fElapsed > kMinShowTime))
		{
			return;
		}

		SlInputDevice* const device = SlInput::GetInputDevice(0);

		if (Network_IsNetworkGame())
		{
			return;
		}

		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(1)].m_released & SlGamepadButton_A) == 0)
		{
			return;
		}
	}

	GotoState(StateID_ShowCountdown);
}
