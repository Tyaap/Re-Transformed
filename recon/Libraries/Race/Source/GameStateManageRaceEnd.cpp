
#include "Libraries/Race/Source/ViewportManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "World.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "PauseHandler.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SecondaryScreenManager.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "RaceNetworkManager.h"
#include "RaceNetPlay.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/StickerFunctions.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "AnimSequenceManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/NetMatch.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"
#include "SeCore/Common/SeClockManager.h"

#include "Finisher.h"
#include "ResourceList.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The state that ends a race: entering it loads its resources, clears a flag, sets the step to 0xE and
// creates the POST_RACE_STRINGS scene in the state's scene helper; when that works the step goes back to 0
// and a flag is set. Stopping the game music switches the mixing to state 0x14 and stops the music. A
// viewport's racer view is hidden or shown through the viewport manager.
// Members are read raw; their names are descriptive.

CSceneHelper g_ManageRaceEnd_SceneHelper;  // 0x00C50520 (descriptive name)

namespace
{
	// Guessed: the names (the step comment above OnUpdate). The race end step, in m_step; 4 has no writer and
	// no name.
	enum
	{
		kStep_SetupViewports = 0,
		kStep_ViewportSequence = 1,
		kStep_NoteResults = 2,
		kStep_SyncResults = 3,
		kStep_ResultsDone = 5,
		kStep_Stickers = 6,
		kStep_Progress = 7,
		kStep_Save = 8,
		kStep_WaitForSave = 9,
		kStep_FadeOut = 10,
		kStep_WaitForFade = 0xB,
		kStep_FadeBackIn = 0xC,
		kStep_Leave = 0xD,
		kStep_CreateScene = 0xE
	};
}

RewardProcessing gRewardProcess;                                      // 0x00C56528

void GameState_ManageRaceEnd::OnEnter()
{
	OnLoadResources();
	m_postRaceDone = 0;
	m_step = kStep_CreateScene;
	if (g_ManageRaceEnd_SceneHelper.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		m_step = kStep_SetupViewports;
		m_sceneReady = 1;
	}
}

// WaitForFinishersOnUpdate: with the post-race timer running and humans racing it counts; with no result yet
// it starts. The race goes on updating. When the timer has run out (the time limit below the post-race time)
// the host (or a local game) completes the race with no result yet, and a network game shows every viewport;
// otherwise every viewport is shown once every human has finished.
void GameState_ManageRaceEnd::WaitForFinishersOnUpdate()
{
	if (RaceHandler::m_bInPostRaceTimer != 0 && RaceHandler::GetNumHumanRacers() >= 1)
	{
		RaceHandler::UpdatePostRaceTimer();
	}
	if (RaceHandler::m_eGameResult == 0 && RaceHandler::m_bInPostRaceTimer == 0)
	{
		RaceHandler::StartPostRaceTimer();
	}
	BaseUpdate();
	if (RaceHandler::m_bInPostRaceTimer != 0 && RaceHandler::m_PostRaceTimer.m_fTime >= RaceHandler::m_PostRaceTimer.m_fEndTime)
	{
		if ((!Network_IsNetworkGame() || Network_AmIHost()) && RaceHandler::m_eGameResult == 0)
		{
			RaceHandler::SendNetMessage_RaceComplete(::eGameResult_Complete, 1);
		}
		if (Network_IsNetworkGame())
		{
			g_ViewportManager.SetViewportFlags(1, 0);
		}
		return;
	}
	if (RaceHandler::GetNumHumanFinishers() == RaceHandler::GetNumHumanRacers())
	{
		g_ViewportManager.SetViewportFlags(1, 0);
	}
}

void GameState_ManageRaceEnd::StopGameMusic()
{
	RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_PostRace);
	RaceHandler::m_pWorld->m_pAudioManager->StopMusic();
}

// OnExit: the race stops, any pause ends at once, the pad slots are used again, the viewports and the
// results scene go, the "GRADS" scene is made (when it is not there yet) and its main group plays from
// "OFF" to "ON", the HUD hides and the second screen clones the first.
// The race's finishing order (a function-local static, built on first use and destroyed at exit): the
// points of each racer, each racer's finishing place, a pointer to the places, and one to the previous
// race's.
// OnUpdate (after waiting for the finishers and counting the time) runs the steps of the race end; without a
// scene manager only step 0xE runs:
// 0  set up the viewports (to 1 when that works, else 0xE);
// 1  play the viewport sequence; once it is done and the race has a result go to 2 (in a network game
// showing every viewport); a flag notes that every human has finished (or, in a timed race, that the
// post-race time ran out);
// 2  note the round (a tournament) or every racer's points and place (a grand prix), then 3 with the results
// to send (flag set) when the race has a result, else 0xE;
// 3  in a running network turn, send this machine's results once; the host re-requests them every second
// until all have arrived and then sends the synced results; when the results are synced (or there is no
// network play) apply them, sort the places of a race type 1 and go to 5;
// 5  -> 6;  6  award each human finisher's stickers;  7  update the progress, find the interesting awards and
// add every local racer's experience to the profile (capped);
// 8  save the profile and start the auto save (not in the demo), 9 wait for it;
// 10 fade out when more than one human races or in mode 0, 11 wait for the fade (full screen for split
// screen, the winner's animation sequence in modes 4 and 0; other modes wait four frames and fade back
// in, 12);
// 13 / 14 leave for the next state of the game mode.
// Not verified against the running game. The names of the unnamed helpers are descriptive.
void GameState_ManageRaceEnd::OnExit()
{
	RaceHandler::StopRace();
	GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndPauseImmediately(0, 1);
	g_UsePadSlots = 1;
	g_ViewportManager.Release();
	g_ManageRaceEnd_SceneHelper.Release();
	const unsigned int grads = Hash("GRADS");
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(grads) == 0)
	{
		const unsigned int scene = Hash("GRADS");
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(scene, true, 0);
	}
	const unsigned int on = Hash("ON");
	const unsigned int off = Hash("OFF");
	const unsigned int group = Hash("GRADS\\MAINGROUP");
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(group, off, on, PLAYBACK_LINEAR, true);
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
}

void GameState_ManageRaceEnd::Hide(unsigned int viewport)
{
	g_ViewportManager.Hide(viewport);
}

void GameState_ManageRaceEnd::Show(unsigned int viewport)
{
	g_ViewportManager.Show(viewport);
}

void GameState_ManageRaceEnd::OnUpdate()
{
	static int nValue = 0;                                                 // 0x00C504D4
	WaitForFinishersOnUpdate();
	m_timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_timer;
	if (GetSceneManager() == 0 && m_step != kStep_CreateScene)
	{
		return;
	}
	switch (m_step)
	{
	case kStep_SetupViewports:
		m_step = kStep_CreateScene;
		if (g_ViewportManager.Init())
		{
			m_step = kStep_ViewportSequence;
			return;
		}
		break;
	case kStep_ViewportSequence:
		g_ViewportManager.Update();
		if (g_ViewportManager.SequenceComplete() && RaceHandler::m_eGameResult != 0)
		{
			if (Network_IsNetworkGame())
			{
				g_ViewportManager.SetViewportFlags(1, 1);
			}
			m_step = kStep_NoteResults;
		}
		if (RaceHandler::m_bInPostRaceTimer == 0)
		{
			if (m_postRaceDone == 0)
			{
				for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
				{
					if (RaceHandler::GetCar(i)->IsHumanControlled() && !RaceHandler::GetIsFinished(i))
					{
						return;
					}
				}
				m_postRaceDone = 1;
				return;
			}
		}
		else if (m_postRaceDone == 0 && RaceHandler_PostRaceTimeUp())
		{
			m_postRaceDone = 1;
			return;
		}
		break;
	case kStep_NoteResults:
		if (GetGameMode() == eGameMode_GrandPrix)
		{
			GrandPrixTournament::RoundComplete();
		}
		else if (GetGameMode() == eGameMode_PartyPlay)
		{
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer != 0)
				{
					const int index = racer->m_index;
					const int points = GetPlacingScreenPointsForRacer(index);
					RaceFinishOrder::GetInstance()->SetPoints(index, points);
					const int racerIndex = racer->m_index;
					const int place = RaceHandler::GetFinalPositionForRacer(i);
					RaceFinishOrder::GetInstance()->SetPlace(racerIndex, place);
				}
			}
		}
		if (RaceHandler::m_eGameResult != 0)
		{
			m_resultsRequestTimer = 0.0f;
			m_step = kStep_SyncResults;
			m_sceneReady = 1;
			return;
		}
		m_step = kStep_CreateScene;
		return;
	case kStep_SyncResults:
	{
		RaceNetPlay* const play = static_cast<RaceNetPlay*>(RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay);
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (play != 0 && match != 0 && match->IsInitialised() && RaceNetworkManager::ms_pSE_RTTI_SINGLETON->IsNetworkError(true) == 0
			&& play->IsTurnRunning())
		{
			if (m_sceneReady != 0)
			{
				play->SendHostMyResults();
				m_sceneReady = 0;
			}
			if (match->IsHost())
			{
				if (!play->AllResultsReceived())
				{
					m_resultsRequestTimer = m_resultsRequestTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
					if (m_resultsRequestTimer <= 0.0f)
					{
						play->SendHostMyResults();
						play->RequestResults();
						m_resultsRequestTimer = 1.0f;
					}
				}
				else
				{
					play->SendSyncResults();
				}
			}
			if (!play->AreResultsSynced())
			{
				break;
			}
			play->ApplySyncResults();
		}
		if (RaceHandler::m_eRaceType == ::eRaceType_Race)
		{
			RaceHandler::SortFinalPositions();
		}
		m_step = kStep_ResultsDone;
		return;
	}
	case 4:
		break;
	case kStep_ResultsDone:
		m_step = kStep_Stickers;
		return;
	case kStep_Stickers:
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (RaceHandler::m_FinalPositions[i].m_racer != 0xFF)
			{
				Racer* const racer = RaceHandler::GetCar(RaceHandler::m_FinalPositions[i].m_racer);
				if (racer != 0 && racer->m_pRacerStats != 0 && racer->m_pRacerInfo != 0 && racer->IsHumanControlled())
				{
					gRewardProcess.AwardRacerStickers(racer, i);
					gRewardProcess.RecordFinish(racer, i);
				}
			}
		}
		m_step = kStep_Progress;
		return;
	case kStep_Progress:
		Progress_UpdateAfterRace();
		gRewardProcess.FindInterestingStuff(RaceHandler::m_iNumActiveRacers);
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer == 0)
			{
				continue;
			}
			const int control = racer->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				continue;
			}
			unsigned int earned = racer->m_experience;
			::cASNProfile* const profile = g_ASNProfile;
			if (::stFrontEndExposedGlobals::GetInstance()->m_maxCoinsEarnedPerRace < earned)
			{
				earned = ::stFrontEndExposedGlobals::GetInstance()->m_maxCoinsEarnedPerRace;
			}
			unsigned int total = profile->m_experience + earned;
			if (::stFrontEndExposedGlobals::GetInstance()->m_maxCoins <= total)
			{
				total = ::stFrontEndExposedGlobals::GetInstance()->m_maxCoins;
			}
			g_ASNProfile->m_experience = total;
		}
		m_step = kStep_Save;
		return;
	case kStep_Save:
		if (cFrontEndManager::m_bIsDemo == 0 && g_ASNProfile != 0)
		{
			g_ASNProfile->OnSave();
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
			m_step = kStep_WaitForSave;
			return;
		}
		m_step = kStep_FadeOut;
		return;
	case kStep_WaitForSave:
		if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
		{
			m_step = kStep_FadeOut;
			return;
		}
		break;
	case kStep_FadeOut:
		if (RaceHandler::GetNumHumanRacers() > 1 || GetGameMode() == eGameMode_WorldTour)
		{
			EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 0.2f, ::eFaderOptions_OverEverything);
			m_step = kStep_WaitForFade;
			return;
		}
		m_step = kStep_Leave;
		return;
	case kStep_WaitForFade:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			if (nValue == 0)
			{
				if (RaceHandler::GetNumHumanRacers() > 1)
				{
					RaceHandler::SetFullScreen(true);
				}
				if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_WorldTour)
				{
					g_AnimSequence.OnEnter();
					m_step = kStep_Leave;
				}
			}
			if (GetGameMode() != eGameMode_TimeAttack && GetGameMode() != eGameMode_WorldTour && ++nValue > 3)
			{
				nValue = 0;
				EmSumoToolNode::FadeScreen(0, 0, 0, 0, 0.2f, ::eFaderOptions_OverEverything);
				m_step = kStep_FadeBackIn;
				return;
			}
		}
		break;
	case kStep_FadeBackIn:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			m_step = kStep_Leave;
			return;
		}
		break;
	case kStep_Leave:
	case kStep_CreateScene:
	{
		int next;
		switch (GetGameMode())
		{
		case eGameMode_WorldTour:
			StopGameMusic();
			StateBase::Goto(StateID_ShowRewardEarned);
			return;
		case eGameMode_Online:
			StopGameMusic();
			next = 0x1B;
			break;
		case eGameMode_PartyPlay:
			StopGameMusic();
			next = 0x12;
			break;
		case eGameMode_SingleRace:
			StateBase::Goto(StateID_ShowResultsSingleRace);
			return;
		case eGameMode_TimeAttack:
			StopGameMusic();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Results, OutputRouting_Main);
			StateBase::Goto(StateID_PostResults);
			return;
		case eGameMode_GrandPrix:
			if (IsFinalRoundComplete())
			{
				StateBase::Goto(StateID_PostResultsGrandPrix);
				return;
			}
			StateBase::Goto(StateID_ShowResultsGrandPrix);
			return;
		default:
			StopGameMusic();
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			return;
		}
		StateBase::Goto(static_cast<StateID>(next));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Results, OutputRouting_Main);
		return;
	}
	default:
		return;
	}
}
