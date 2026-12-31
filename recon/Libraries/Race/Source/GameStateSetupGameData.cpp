// The state that builds the race: OnEnter resets and places the water ambience, places the automatic audio
// nodes and starts the Wwise and cameo managers (OnGameStart), then waits four frames. OnUpdate runs three
// steps: the race state (the race type and laps -- a set lap count wins -- and the time limit of the current
// game), the game world, then the weapon pods, the director's game (the configured one, or the track's
// default for the difficulty (from the track info)), the director's start values and the next state (10
// for the ApprovalsViewer event, 4 otherwise, with the pop-ups closed).
#include "CameoObjectManager.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameConfig.h"
#include "GameInfo.h"
#include "GameState_SetupGameData.h"
#include "ErrorHandlingManager.h"
#include "RaceDirector.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "TrackManager.h"
#include "Libraries/Race/Source/RacingGame/WaterAmbience.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "World.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "GenHashTable_GameHashes.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

// GameState_SetupGameData::OnUpdate's steps, one a frame (Done: nothing left). Guessed: the names.
enum
{
	kSetupStep_ResetRace = 0,
	kSetupStep_SetupWorld = 1,
	kSetupStep_ChooseGame = 2,
	kSetupStep_Done = 3
};

int g_sSetupGameState;  // 0x00C4F028

void GameState_SetupGameData::OnEnter()
{
	WaterAmbienceManager* const water = RaceHandler::m_pWorld->m_pAudioManager->m_pWaterAmbience;
	water->Reset();
	water->SetUpFromScene();
	RaceHandler::m_pWorld->m_pAudioManager->AutoPlaceNodesForLevel();
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		static_cast<SeManagerBase*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON)->OnGameStart(0);
	}
	static_cast<SeManagerBase*>(CameoObjectManager::ms_pSE_RTTI_SINGLETON)->OnGameStart(0);
	const float kWaitTime = 4.0f / 60.0f;  // seconds (the original's 4 updates)
	m_wait = SeTickRate::TicksIn(kWaitTime);
	g_sSetupGameState = kSetupStep_ResetRace;
}

void GameState_SetupGameData::OnUpdate()
{
	switch (g_sSetupGameState)
	{
	case kSetupStep_ResetRace:
	{
		if (m_wait != 0)
		{
			--m_wait;
			return;
		}
		const int timeLimit = RaceHandler::m_pCurrentGame->m_timeLimit;
		int numLaps = RaceHandler::m_pCurrentGame->m_numLaps;
		const int numRacers = GameManager::m_GameConfig.m_numCars;
		if (GameManager::m_GameConfig.m_numLapsOverride >= 0 && numLaps >= 0)
		{
			numLaps = GameManager::m_GameConfig.m_numLapsOverride;
		}
		WeaponPodManager::ms_pSE_RTTI_SINGLETON->Restart();
		RaceHandler::Reset();
		RaceHandler::SetInitialRaceState(numRacers, numLaps, static_cast<float>(timeLimit));
		++g_sSetupGameState;
		break;
	}
	case kSetupStep_SetupWorld:
		if (RaceHandler::SetupGameWorld(false) != 0)
		{
			++g_sSetupGameState;
		}
		break;
	case kSetupStep_ChooseGame:
	{
		RaceHandler::InitCarRaceStats();
		unsigned int game = GameManager::m_GameConfig.m_game;
		const int difficulty = GameManager::m_GameConfig.m_difficulty;
		if (GameManager::m_GameConfig.m_useTrackGames != 0 || GameManager::m_GameConfig.m_games[difficulty] == 0)
		{
			if (game == 0)
			{
				GameManager::m_GameConfig.m_games[0] = GameManager::m_GameConfig.m_mirrored != 0 ?
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassCProfile :
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassCProfile;
				GameManager::m_GameConfig.m_games[1] = GameManager::m_GameConfig.m_mirrored != 0 ?
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassBProfile :
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassBProfile;
				GameManager::m_GameConfig.m_games[2] = GameManager::m_GameConfig.m_mirrored != 0 ?
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassAProfile :
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassAProfile;
				GameManager::m_GameConfig.m_games[3] = GameManager::m_GameConfig.m_mirrored != 0 ?
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassASProfile :
					RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassASProfile;
				game = GameManager::m_GameConfig.m_games[GameManager::m_GameConfig.m_difficulty];
			}
		}
		else if (game == 0)
		{
			game = GameManager::m_GameConfig.m_games[difficulty];
		}
		RaceHandler::m_RaceDirector.SetCurrentGame(game);
		RaceHandler::m_RaceDirector.m_rival = GameManager::m_GameConfig.m_startValue;
		RaceHandler::m_RaceDirector.m_rivalProfile = -1;
		const EventInfo* const event = GameManager::m_GameConfig.m_pEvent;
		if (event != 0 && event->m_nameHash == HASH_ApprovalsViewer)
		{
			GotoState(StateID_Viewer);
			++g_sSetupGameState;
			break;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->m_openCounter = 0;
		GotoState(StateID_ShowPreGameSequence);
		++g_sSetupGameState;
		break;
	}
	}
}
