// Restarting a race: the music and audio start over, the stickers and the cameo objects reset,
// the screen fades to black and the physics and the clock stop; OnUpdate then rebuilds the race
// (stage 1 waits for the fade, 2 rebuilds, 3 waits ten frames, puts the racers on the starting grid,
// goes to the next state and fades back in). On exit the "GRADS" scene goes and, in the modes 0
// and 4, the animation sequence ends.
#include "AnimSequenceManager.h"
#include "CameoObjectManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameManager.h"
#include "GameState_RestartRace.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "RaceDirector.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "GrandPrixTournament.h"
#include "GameConfig.h"
#include "GameInfo.h"
#include "GameDatabase.h"
#include "TrackManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const float kSettleTime = 10.0f / 60.0f;  // seconds (the original's 10 updates)
	const float g_BlendOutTime = 0.3f;
}

void GameState_RestartRace::ResetAudio()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_None, OutputRouting_Main);
	RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Intro);
	RaceHandler::m_pWorld->m_pAudioManager->StopMusic();
	RaceHandler::m_pWorld->m_pAudioManager->PlayMusic();
	RaceHandler::m_pWorld->m_pAudioManager->RestartAudio(1);
	RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_PreRace_Intro);
}

void GameState_RestartRace::OnExit()
{
	if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("GRADS")))
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("GRADS"));
	}
	if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_WorldTour)
	{
		g_AnimSequence.OnExit();
	}
}

void GameState_RestartRace::OnEnter()
{
	ResetAudio();
	GameManager::ms_pSE_RTTI_SINGLETON->StickersReset();
	CameoObjectManager::ms_pSE_RTTI_SINGLETON->OnReset();
	m_stage = RestartRaceStage_WaitForFade;
	EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, g_BlendOutTime, eFaderOptions_OverEverything);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 0;
	SeClockManager::ms_pSE_RTTI_SINGLETON->Pause();
	m_frames = 0;
}

// The rebuild (stage 2) sets the race up again as GameState_SetupGameData does: the physics and
// the clock run, a multi-round event's first track is taken again, the race director gets the game
// (the configured one, else the one for the difficulty, the track's defaults - mirrored or not -
// when the configuration has none), the race state is reset with the configured racers and laps
// (the configured lap count overrides the game's) and the world, the race statistics, the
// positions, the grand prix, the weapons and the screen effects are reset.
void GameState_RestartRace::OnUpdate()
{
	switch (m_stage)
	{
	case RestartRaceStage_WaitForFade:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			m_stage = RestartRaceStage_Rebuild;
		}
		return;

	case RestartRaceStage_Rebuild:
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
		SeClockManager::ms_pSE_RTTI_SINGLETON->UnPause();
		const int timeLimit = RaceHandler::m_pCurrentGame->m_timeLimit;
		int numLaps = RaceHandler::m_pCurrentGame->m_numLaps;
		const EventInfo* const event = GameManager::m_GameConfig.m_pEvent;
		const int numRacers = GameManager::m_GameConfig.m_numCars;
		if (event->m_numRounds > 1)
		{
			GameManager::m_GameConfig.AddTrack(event->m_tracks[0], GameManager::m_GameConfig.m_mirrored != 0);
		}
		const int difficulty = GameManager::m_GameConfig.m_difficulty;
		unsigned int game;
		if (GameManager::m_GameConfig.m_useTrackGames == 0 && GameManager::m_GameConfig.m_games[difficulty] != 0)
		{
			game = GameManager::m_GameConfig.m_game;
			if (game == 0)
			{
				game = GameManager::m_GameConfig.m_games[difficulty];
			}
		}
		else
		{
			game = GameManager::m_GameConfig.m_game;
			if (game == 0)
			{
				const int mirrored = GameManager::m_GameConfig.m_mirrored;
				GameManager::m_GameConfig.m_games[0] = mirrored != 0 ? RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassCProfile
					: RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassCProfile;
				GameManager::m_GameConfig.m_games[1] = mirrored != 0 ? RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassBProfile
					: RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassBProfile;
				GameManager::m_GameConfig.m_games[2] = mirrored != 0 ? RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassAProfile
					: RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassAProfile;
				GameManager::m_GameConfig.m_games[3] = mirrored != 0 ? RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultMirrorClassASProfile
					: RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_defaultClassASProfile;
				game = GameManager::m_GameConfig.m_games[difficulty];
			}
		}
		RaceHandler::m_RaceDirector.SetCurrentGame(game);
		if (GameManager::m_GameConfig.m_numLapsOverride >= 0 && numLaps >= 0)
		{
			numLaps = GameManager::m_GameConfig.m_numLapsOverride;
		}
		WeaponPodManager::ms_pSE_RTTI_SINGLETON->Restart();
		RaceHandler::Reset();
		RaceHandler::SetInitialRaceState(numRacers, numLaps, static_cast<float>(timeLimit));
		RaceHandler::SetupGameWorld(true);
		RaceHandler::InitCarRaceStats();
		RaceHandler::UpdateCurrentPositions();
		GrandPrixTournament::Init(&GameManager::m_GameConfig);
		RaceHandler::m_pWorld->m_pWeaponManager->Reset();
		RaceHandler::m_pWorld->m_pEffectsManager->ResetScreenSplashes();
		RaceHandler::m_pWorld->m_pEffectsManager->ResetScreenPortalEffects();
		m_stage = RestartRaceStage_Settle;
		return;
	}

	case RestartRaceStage_Settle:
		if (static_cast<int>(++m_frames) <= SeTickRate::TicksIn(kSettleTime))
		{
			return;
		}
		RaceHandler::InitStartingGrid(0);
		GotoState(StateID_ShowPreGameSequence);
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, g_BlendOutTime, eFaderOptions_OverEverything);
		return;
	}
}
