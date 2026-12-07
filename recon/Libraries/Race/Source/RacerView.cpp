#include "Libraries/Race/Source/ViewportManager.h"

#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlCore/Common/SlStringT.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include <math.h>
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"

#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "MotionFXRumble.h"
#include "ServiceList.h"
#include "SuMTRand.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeCore/Common/SeClockManager.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD { class MsgParam; }

// A racer's view of the pre-race sequence: two scene helpers shown and hidden
// together, and the sequence step: running in steps 1 .. 7, complete at 8 or 9.

namespace
{
	// Guessed: the names but Complete and Done. The finish sequence step, in m_step: helper A shows FINISHED and
	// helper B PLACING, each in, hold and out; NotCreated stands until Create has the display lists.
	enum
	{
		kStep_Finished = 0,
		kStep_FinishedIn = 1,
		kStep_FinishedHold = 2,
		kStep_FinishedOut = 3,
		kStep_Placing = 4,
		kStep_PlacingIn = 5,
		kStep_PlacingHold = 6,
		kStep_PlacingOut = 7,
		kStep_Complete = 8,
		kStep_Done = 9,
		kStep_NotCreated = 10
	};

	struct WaitingParams
	{
		unsigned int m_textHash;
		float m_value;
	};

	struct TimerParams
	{
		float m_timeLeft;
		float m_unknown4;
		float m_unknown8;
		int m_format;
	};

	// the announcer's shouts for the best human's first, second and third place (count, shouts)
	struct PodiumShouts
	{
		unsigned int m_count;
		unsigned int m_shouts[6];
	};
}

float RaceEnd_GetTimeLeft();                                                // 0x008C0670

extern const char* g_RacerView_PlacingNames[10] = {
	"RESULTS_1ST", "RESULTS_2ND", "RESULTS_3RD", "RESULTS_4TH",
	"RESULTS_5TH", "RESULTS_6TH", "RESULTS_7TH", "RESULTS_8TH",
	"RESULTS_9TH", "RESULTS_10TH"
};                            // 0x00BB24C0 ("RESULTS_1ST".."RESULTS_10TH")

CRacerView::~CRacerView()
{
}

float RaceEnd_GetTimeLeft()
{
	float left = RaceHandler::m_PostRaceTimer.m_fEndTime - RaceHandler::m_PostRaceTimer.m_fTime;
	if (0.0 > left)
	{
		left = 0.0f;
	}
	return left;
}

// Each of the five views is a global; its strings have room for the texts it shows.
CRacerView::CRacerView() : m_pointsText(0x40), m_finishedText(2)
{
	m_finishedText.m_pBuffer[0] = 0;
}

void CRacerView::SetRacerIndex(int index)
{
	m_racerIndex = index;
}

bool CRacerView::SequenceStarted()
{
	const int step = m_step;
	if (step > 0 && step < kStep_Complete)
	{
		return true;
	}
	return false;
}

bool CRacerView::SequenceComplete()
{
	const int step = m_step;
	return step == kStep_Complete || step == kStep_Done;
}

// The HUD follows two states of the race's end: the message that it waits for other players, and the
// timer of the time left, which chimes when it starts, counts the last seconds and sounds when it is up.
void CRacerView::UpdateTimerAndWaiting(int timerOn, int waitingOn)
{
	const int index = m_racerIndex;
	if (RaceHandler::m_ppCar == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	const Racer* const racer = RaceHandler::m_ppCar[index];
	if (racer == 0)
	{
		return;
	}
	if (waitingOn == 0)
	{
		if (m_nameTagShown != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_HIDE, racer->m_view, 0, 0);
		}
	}
	else if (m_nameTagShown == 0)
	{
		const WaitingParams waiting = { Hash("WAITING_FOR_PLAYERS"), -1.0f };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view, reinterpret_cast<const HUD::MsgParam*>(&waiting), 2);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
	}
	m_nameTagShown = waitingOn;
	if (timerOn == 0)
	{
		if (m_markerShown != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, racer->m_view, 0, 0);
		}
	}
	else
	{
		if (m_markerShown == 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
			m_sequenceTime = RaceEnd_GetTimeLeft();
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Chime", 0, 0);
		}
		float timeLeft = RaceHandler::m_PostRaceTimer.m_fEndTime - RaceHandler::m_PostRaceTimer.m_fTime;
		if (timeLeft < 0.0f)
		{
			timeLeft = 0.0f;
		}
		const TimerParams timer = { timeLeft, 0.0f, 0.0f, HUD::TimerFormat_Floor };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, reinterpret_cast<const HUD::MsgParam*>(&timer), 4);
		const float previousSecond = static_cast<float>(floor(m_sequenceTime));
		const float second = static_cast<float>(floor(timeLeft));
		m_sequenceTime = timeLeft;
		if (second == 0.0f && previousSecond > 0.0f)
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_TimeUp", 0, 0);
		}
		else if (second > 3.0f && second != previousSecond)
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Count", 0, 0);
		}
		else if (previousSecond != second)
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Count_final", 0, 0);
		}
	}
	m_markerShown = timerOn;
}

void CRacerView::Hide()
{
	m_helperB.Hide();
	m_helperA.Hide();
}

void CRacerView::Show()
{
	m_helperB.Show();
	m_helperA.Show();
}

void CRacerView::Release()
{
	const int index = m_racerIndex;
	if (RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace)
	{
		const Racer* const racer = RaceHandler::m_ppCar[index];
		if (racer != 0)
		{
			HUD::HUDManager* const hud = RaceHandler::m_pWorld->m_pHUDManager;
			if (m_nameTagShown != 0)
			{
				hud->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_HIDE, racer->m_view, 0, 0);
			}
			m_nameTagShown = 0;
			if (m_markerShown != 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, racer->m_view, 0, 0);
			}
			m_markerShown = 0;
		}
	}
	m_helperA.Release();
	m_helperB.Release();
}

bool CRacerView::Init(int player, int players)
{
	static unsigned int pSplitTable[5] = { 0u, 1u, 2u, 4u, 4u };          // 0x00BB24AC
	m_sequenceTime = -1.0f;
	m_markerShown = 0;
	m_nameTagShown = 0;
	m_step = kStep_NotCreated;
	SlStringT<char> name;
	m_hudVisible = 1;
	m_sceneVisible = 1;
	const unsigned int viewport = RaceHandler::m_pWorld->m_pCameraManager->m_isFullScreen == 1 ? 0 : static_cast<unsigned int>(player + 1);
	const unsigned int layout = pSplitTable[players];
	name.Sprintf("FINISHED_%uP_P%u", layout, player + 1);
	if (!m_helperA.CreateDisplayList(name.AsChar(), viewport))
	{
		return false;
	}
	name.Sprintf("PLACING_%uP_P%u", layout, player + 1);
	if (!m_helperB.CreateDisplayList(name.AsChar(), viewport))
	{
		return false;
	}
	m_step = kStep_Finished;
	m_initialised = 1;
	return true;
}

// The view's race-end sequence, a step a frame (the timer counts the frame time; the master
// player's skip input ends a wait early): once the racer finishes, its rumble stops and the
// game types show its finish swipe; when every local human has finished the racer reacts (by its
// place) and the "finished" panel plays; then three seconds, the swipe hides; for the modes with
// a results panel, the announcer shouts the best human's podium place and the panel shows the
// place (or DNF / ELIMINATED), the character picture and the GP points, with the race-complete
// jingle and front-end music in the grand prix and its mode 3; five seconds, the panel goes; the
// sequence ends complete (8: the timer and the network wait) or done (9); 10 quits the game.
void CRacerView::Update()
{
	const bool skip = InputSkip(cFrontEndManager::m_MasterPlayerDevice, 0, 0);
	m_timer.m_fElapsed += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	switch (m_step)
	{
	case kStep_Finished:
	{
		static unsigned int s_titles[6] = { Hash("TITLE_FINISH"), Hash("TITLE_FINISH"), Hash("TIME_OVER"), Hash("ELIMINATED"), Hash("FAILED"), Hash("TIME_OVER") };
		Racer* const car = RaceHandler::GetCar(m_racerIndex);
		const bool finished = RaceHandler::GetIsFinished(m_racerIndex);
		if (finished && car != 0)
		{
			MotionFXRumble* const rumble = static_cast<MotionFXRumble*>(car->m_services.GetService(ServiceHash_MOTIONFX_RUMBLE));
			if (rumble != 0)
			{
				rumble->StopParamControl();
			}
		}
		const int reason = RaceHandler::GetFinishReason(m_racerIndex);
		if (finished && m_initialised != 0)
		{
			m_initialised = 0;
			RaceHandler::m_pGameType->ShowEliminatedSwipe(m_racerIndex, static_cast<::eFinishReason>(reason));
			if (RaceHandler::m_pGameSecondaryType != 0)
			{
				RaceHandler::m_pGameSecondaryType->ShowEliminatedSwipe(m_racerIndex, static_cast<::eFinishReason>(reason));
			}
			if (car != 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TEXT_RESET, car->m_view, 0, 0);
			}
		}
		const unsigned int racers = RaceHandler::GetNumLocalHumanRacers();
		if (finished && static_cast<unsigned int>(RaceHandler::GetNumLocalHumanFinishers()) >= racers)
		{
			if (car != 0)
			{
				RaceHandler::m_pGameType->ResetEliminationDisable(m_racerIndex);
				if (RaceHandler::m_pGameSecondaryType != 0)
				{
					RaceHandler::m_pGameSecondaryType->ResetEliminationDisable(m_racerIndex);
				}
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TEXT_RESET, car->m_view, 0, 0);
				GenHashTable_AnimationHashes reaction;
				if (reason != ::eFinishReason_Finished)
				{
					reaction = HASH_Reaction_Sad;
				}
				else if (RaceHandler::m_iNumActiveRacers >= 1 && car->m_index == RaceHandler::m_pRacePositions[0].m_racer)
				{
					reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
				}
				else if ((RaceHandler::m_iNumActiveRacers >= 2 && car->m_index == RaceHandler::m_pRacePositions[1].m_racer)
					|| (RaceHandler::m_iNumActiveRacers >= 3 && car->m_index == RaceHandler::m_pRacePositions[2].m_racer))
				{
					reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish2ndOr3rd);
				}
				else
				{
					reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLower);
				}
				car->RequestRacerReaction(reaction, 0.0f, 1);
			}
			m_helperA.ChangeObjectString("FINISHED_TEXT", &m_finishedText);
			m_helperA.WaitObjectAnim("MAIN_GROUP");
			m_step = kStep_FinishedIn;
		}
		UpdateTimerAndWaiting(RaceHandler::m_bInPostRaceTimer != 0 && !finished, 0);
		break;
	}
	case kStep_FinishedIn:
		if (m_helperA.ObjectAnimFinished() || skip)
		{
			m_timer.m_fLimit = m_timer.m_fDuration = 3.0f;
			m_timer.m_fElapsed = 0.0f;
			m_step = kStep_FinishedHold;
		}
		break;
	case kStep_FinishedHold:
		if (m_timer.HasExpired() || skip)
		{
			m_step = kStep_FinishedOut;
			RaceHandler::m_pGameType->HideEliminatedSwipe(m_racerIndex);
			if (RaceHandler::m_pGameSecondaryType != 0)
			{
				RaceHandler::m_pGameSecondaryType->HideEliminatedSwipe(m_racerIndex);
			}
		}
		break;
	case kStep_FinishedOut:
		if (m_helperA.ObjectAnimFinished())
		{
			m_helperA.ChangeObjectString("FINISHED_TEXT", &m_finishedText);
			switch (GetGameMode())
			{
			case eGameMode_WorldTour:
				switch (GetEventType())
				{
				case eEventType_SingleRace: case eEventType_Knockout: case eEventType_BoostRace:
					m_step = kStep_Placing;
					break;
				case eEventType_RingRace: case eEventType_Overtake: case eEventType_DriftChallenge: case eEventType_BoostChallenge:
					m_step = kStep_Complete;
					break;
				default:
					m_step = kStep_Done;
					break;
				}
				break;
			case eGameMode_Online:
				switch (GetEventType())
				{
				case eEventType_SingleRace: case eEventType_Battle: case eEventType_Knockout: case eEventType_RingRace: case eEventType_CaptureTheChao: case eEventType_CrazyConga: case eEventType_Swag: case eEventType_DriftChallenge: case eEventType_BoostChallenge: case eEventType_BoostRace:
					m_step = kStep_Placing;
					break;
				default:
					m_step = kStep_Placing;
					break;
				}
				break;
			case eGameMode_PartyPlay: case eGameMode_SingleRace: case eGameMode_GrandPrix:
				m_step = kStep_Placing;
				break;
			default:
				m_step = kStep_Done;
				break;
			}
		}
		break;
	case kStep_Placing:
	{
		const PodiumShouts shouts[3] = {
			{ 6,{ HASH_Congratulations_1stPlace, HASH_YouDidIt_1stPlace, HASH_1stPlace_Awesome, HASH_Outstanding_1stPlace, HASH_SuperbDriving_1stPlace, HASH_1stPlace } },
			{ 6,{ HASH_Congratulations_2ndPlace, HASH_GreatDriving_2ndPlace, HASH_Excellent_2ndPlace, HASH_WayToGo_2ndPlace, HASH_2ndPlace_GreatWork, HASH_2ndPlace } },
			{ 5,{ HASH_Congratulations_3rdPlace, HASH_GoodJob_3rdPlace, HASH_NiceWork_3rdPlace, HASH_GoodGoing_3rdPlace, HASH_3rdPlace, 0 } } };
		const int place = RaceHandler::GetFinalPositionForRacer(m_racerIndex);
		if (m_racerIndex == RaceHandler::GetBestHumanRacer() && place <= 2)
		{
			const unsigned int shout = shouts[place].m_shouts[RandGame.genrand_u32(shouts[place].m_count)];
			static_cast<GameAudioManager*>(RaceHandler::m_pWorld->m_pAudioManager)->m_announcerQueue.ClearAllEntries();
			Announcer::PlayAnnouncerShout(shout, 1, 0xFA, 2000);
		}
		int reason = RaceHandler::GetFinishReason(m_racerIndex);
		if (GetEventType() == eEventType_Battle)
		{
			reason = ::eFinishReason_Finished;
		}
		int showPoints = 1;
		switch (reason)
		{
		case ::eFinishReason_Eliminated:
			m_helperB.ChangeObjectString("FINISHING_POS_TEXT", Hash("ELIMINATED"));
			showPoints = 0;
			break;
		case ::eFinishReason_TimeOver:
		case ::eFinishReason_Failed:
		case ::eFinishReason_Beaten:
			m_helperB.ChangeObjectString("FINISHING_POS_TEXT", Hash("DNF"), Hash("POST_RACE_STRINGS"));
			showPoints = 0;
			break;
		default:
		{
			const int position = RaceHandler::GetFinalPositionForRacer(m_racerIndex);
			m_helperB.ChangeObjectString("FINISHING_POS_TEXT", Hash(position >= 0 && position < 10 ? g_RacerView_PlacingNames[position] : "DUMMY"));
			break;
		}
		}
		RacerInfo* const info = GetRacerInfoForCar(m_racerIndex);
		if (info != 0)
		{
			const char* const name = info->m_pName;
			const int length = static_cast<int>(strlen(name));
			char picture[52];
			picture[0] = 'C';
			picture[1] = 'H';
			picture[2] = 'A';
			picture[3] = 'R';
			picture[4] = '_';
			for (int i = 0; i < length; ++i)
			{
				picture[5 + i] = static_cast<char>(name[i] >= 'a' && name[i] <= 'z' ? name[i] - 0x20 : name[i]);
			}
			picture[5 + length] = 0;
			m_helperB.SetNewTexture("CHARACTER_PIC", info->m_imageUnlockHash, Hash(picture));
		}
		const int points = reason == ::eFinishReason_Finished ? GetPlacingScreenPointsForRacer(m_racerIndex) : 0;
		if (GetGameMode() == eGameMode_GrandPrix && showPoints != 0)
		{
			sprintf_s(m_pointsText.m_pBuffer, m_pointsText.m_uSize, "%d", points);
			m_helperB.ChangeObjectString("GP_POINTS", &m_pointsText);
			m_helperB.ChangeObjectString("GP_POINTS_TEXT", Hash(points == 1 ? "GP_POINT" : "GP_POINTS"));
		}
		else
		{
			m_helperB.HideObject("GP_POINTS", true);
			m_helperB.HideObject("GP_POINTS_TEXT", true);
		}
		m_helperB.PlayObjectAnim("MAIN_GROUP", "OFF", "ON", PLAYBACK_LINEAR, true);
		m_helperB.WaitObjectAnim("MAIN_GROUP");
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_TrackCharacterTitleOn, OutputRouting_Main);
		if (GetGameMode() == eGameMode_GrandPrix || GetGameMode() == eGameMode_SingleRace)
		{
			static_cast<GameAudioManager*>(RaceHandler::m_pWorld->m_pAudioManager)->SetMixingState(AudioState_PostRace);
			RaceHandler::m_pWorld->m_pAudioManager->StopMusic();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayJingle(SlAudio_Wwise::GetIDFromString("Play_jing_Race_Complete"), OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Results, OutputRouting_Main);
		}
		m_step = kStep_PlacingIn;
		break;
	}
	case kStep_PlacingIn:
		if (m_helperB.ObjectAnimFinished() || skip)
		{
			m_timer.m_fLimit = m_timer.m_fDuration = 5.0f;
			m_timer.m_fElapsed = 0.0f;
			m_step = kStep_PlacingHold;
		}
		break;
	case kStep_PlacingHold:
		if (m_timer.HasExpired() || skip)
		{
			m_helperB.PlayObjectAnim("MAIN_GROUP", "ON", "OFF", PLAYBACK_LINEAR, true);
			m_step = kStep_PlacingOut;
		}
		break;
	case kStep_PlacingOut:
		if (m_helperB.ObjectAnimFinished())
		{
			switch (GetGameMode())
			{
			case eGameMode_WorldTour:
				switch (GetEventType())
				{
				case eEventType_SingleRace: case eEventType_Knockout: case eEventType_Versus: case eEventType_BoostRace:
					m_step = kStep_Complete;
					break;
				case eEventType_RingRace: case eEventType_Overtake: case eEventType_Swag: case eEventType_DriftChallenge: case eEventType_BoostChallenge:
					m_step = kStep_Done;
					break;
				default:
					m_step = kStep_Done;
					break;
				}
				break;
			case eGameMode_Online: case eGameMode_PartyPlay: case eGameMode_SingleRace: case eGameMode_GrandPrix:
				m_step = kStep_Complete;
				break;
			default:
				m_step = kStep_Done;
				break;
			}
		}
		break;
	case kStep_Complete:
		UpdateTimerAndWaiting(RaceHandler::m_bInPostRaceTimer != 0 && m_hudVisible != 0, Network_IsNetworkGame() && m_sceneVisible != 0);
		break;
	case kStep_NotCreated:
		GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
		break;
	}
}
