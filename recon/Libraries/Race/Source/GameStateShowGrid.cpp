// Identifiers that are not from the matched symbols are descriptive guesses: the g_* stand-in declarations for globals,
// the k* constants and the locals.
// m_timer is a StateTimer; its duration and limit are only ever set to 15.0f here.
// OnUpdate calls an empty function many classes share, with the GameAudioManager (World's member) and the frame time:
// GameAudioManager::UpdatePlayStartLineBlips, empty in this build.
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameInfo.h"
#include "GameState_ShowGrid.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "RaceHandlerScenicCamera.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kMaxShowTime = 15.0f; // Guessed: the name.
	const float kMinShowTime = 2.0f;                    // the grid cameras cannot be skipped before this
}

void GameState_ShowGrid::OnEnter()
{
	RaceHandler::m_eRaceSituation = ::eRaceSituation_Grid;

	if (RaceHandler::m_pCurrentGame->m_showGrid == 0)
	{
		Goto(StateID_ShowCountdown);
	}
	else
	{
		RaceHandler::SetFullScreen(!RaceHandler::StartScenicCameras("GridCameras", ::eCameraGroupType_Single, 0));
	}

	m_timer.m_fLimit = kMaxShowTime;
	m_timer.m_fDuration = kMaxShowTime;
	m_timer.m_fElapsed = 0.0f;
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

	if (RaceHandler::m_CurrentCamera.m_index >= 0 &&
		RaceHandler::m_pTrack->m_pCameraGroup != 0)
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

	Goto(StateID_ShowCountdown);
}
