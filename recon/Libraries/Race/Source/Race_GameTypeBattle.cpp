#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "RaceDirector.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeBattle.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerLives.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "WTEventInfo.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "World.h"
#include "GameEventTypeHashes.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "Libraries/Race/Source/RacingGame/SmsMsgParam.h"
#include <map>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"

#include <stdlib.h>
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ResourceList.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "GameConfig.h"
#include "GameDatabase.h"
#include <stdio.h>
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"

#include "User.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Finisher;

static int m_LastManTime = 31;                                       // 0x00B8B560  "Last_man_timer"
static int m_Lives = 3;  // 0x00B8B564 (file static), "Lives"
static int m_InvulnerableTime = 4;                                    // 0x00B8B568  "Invulnerable_time"
extern const char* g_Battle_ArenaTuningFile = "GameData\\BattleArena_Tuning.dat"; // 0x00B8B558  "GameData\\BattleArena_Tuning.dat"
extern const char* g_Battle_RaceTuningFile = "GameData\\BattleRace_Tuning.dat"; // 0x00B8B55C  "GameData\\BattleRace_Tuning.dat"
int g_Battle_DogfightTime = 240;                                      // 0x00B8B56C  "DogfightTime"
float g_Battle_HitTextTime = 1.0f;                                    // 0x00B8B574  how long the hit texts show
float g_Battle_LastManTextTime = 2.0f;                                      // 0x00B8B578  (2)
static int m_DogFightLives = 30;                                      // 0x00B8B570  "DogfightLives"
int g_Battle_AITuning;                                                       // 0x00C4B748  "AI_Tuning"

namespace
{
	const unsigned int kRacerFlags_Eliminated = 0x6000000;

	// Guessed: the name.
	enum
	{
		kModeEvent_CompletedDelay = 0x1000
	};

	enum
	{
		kBattleEvent_Ghosted = 0x20,
		kBattleEvent_GhostedByHit = 0x40,
		kBattleEvent_Eliminated = 0x80,
		kBattleEvent_Hit = 0x100,
		kBattleEvent_Resurrected = 0x200,
		kBattleEvent_Score = 0x0E362F4A,
	};
}

// The battle announcement hash lists: static std::map<unsigned int, unsigned int> objects (character name hash ->
// announcement hash) filled by the Populate functions below.

typedef std::map<unsigned int, unsigned int> HashToHashMap;

HashToHashMap g_GhostHashes;                 // 0x00C4B790
HashToHashMap g_ResurrectHashes;             // 0x00C4B7A0
HashToHashMap g_YouHitHashes;                // 0x00C4B7B0

namespace
{
	// The qsort callback (passed by SortFinalPositions):
	// the finisher order by current race position
	int __cdecl CompareFinishers(const void* a, const void* b)
	{
		const int first = RaceHandler::GetCurrentPosition(*static_cast<const int*>(a));
		const int second = RaceHandler::GetCurrentPosition(*static_cast<const int*>(b));
		if (first > second)
		{
			return 1;
		}
		return first >= second ? 0 : -1;
	}
}

void Race_GameTypeBattle::SortFinalPositions(Finisher* finishers, int count)
{
	if (RaceHandler::m_eGameResult == 0)
	{
		qsort(finishers, static_cast<size_t>(count), 8, CompareFinishers);
	}
}

void Race_GameTypeBattle::OnNetMessage_Respot(Racer* racer)
{
	if (m_useLaps != 0)
	{
		RacerLives* const lives = static_cast<RacerLives*>(
			racer->m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			racer->m_pRacerStats->m_lives = static_cast<unsigned char>(m_DogFightLives);
			lives->Enable(0.0f);
		}
	}
}

int Race_GameTypeBattle::GetInterestedInVehicularCollision()
{
	return m_interestedInVehicularCollision != 0 && m_ghostHitTimer <= 0.0f;
}

void Race_GameTypeBattle::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (m_ghostCollisions != 0)
	{
		ProcessGhostCollisions(first, second);
	}
}

void Race_GameTypeBattle::DoModeTutorial()
{
	if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
	{
		ShowModeInitialTutorial(TUTORIAL_BATTLE_RACE);
		return;
	}
	ShowModeInitialTutorial(TUTORIAL_BATTLE_101);
}

void Race_GameTypeBattle::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex)
{
	if (data != 0)
	{
		Worksheet* const sheet = data->GetWorksheet(sheetName);
		if (sheet != 0)
		{
			Column* const column = sheet->GetColumnByIndex(columnIndex);
			if (column != 0)
			{
				if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
				{
					g_Battle_AITuning = column->GetInt("AI_Tuning", g_Battle_AITuning);
					Reset();
					return;
				}

				m_LastManTime = column->GetInt("Last_man_timer", m_LastManTime);
				m_InvulnerableTime = column->GetInt("Invulnerable_time", m_InvulnerableTime);
				m_Lives = column->GetInt("Lives", m_Lives);
				m_DogFightLives = column->GetInt("DogfightLives", m_DogFightLives);
				g_Battle_DogfightTime = column->GetInt("DogfightTime", g_Battle_DogfightTime);
				m_ghostLives = static_cast<unsigned char>(
					column->GetInt("Ghost_lives", m_ghostLives));
				m_ghostHitRadius = static_cast<unsigned char>(
					column->GetInt("Ghost_hit_radius", m_ghostHitRadius));
			}
		}
	}
	Reset();
}

Race_GameTypeBattle::~Race_GameTypeBattle()
{
}

void Race_GameTypeBattle::Reset()
{
	Race_GameTypeBase::Reset();

	m_useLaps = 0;
	m_gameOver = 0;
	m_ghostCollisions = 1;
	m_modeFlag = 1;
	m_ghostHittable = 1;
	if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace && GetGameMode() == eGameMode_WorldTour)
	{
		m_ghostCollisions = 0;
	}

	m_shown = 0;
	m_addFinishers = 1;
	m_interestedInVehicularCollision = 1;
	m_timer = static_cast<float>(m_LastManTime);
	m_lastRacerWithLives = 0;
	m_finished = 0;
	m_completeDelay = 0.0f;
	m_timeLeft = m_useLaps != 0 ? static_cast<float>(g_Battle_DogfightTime) : -1.0f;

	Race_GameTypeBase::Reset();

	if (g_Battle_AITuning != 0)
	{
		RaceHandler::m_RaceDirector.SetCurrentGame(static_cast<unsigned int>(g_Battle_AITuning));
	}

	for (int i = 0; i < 10; ++i)
	{
		m_scores[i] = 0.0f;
		m_finishers[i] = -1;
	}
	m_numFinishers = 0;
	m_racersReset = 0;
}

void Race_GameTypeBattle::UpdateCurrentPositions(RacePosition* positions)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	if (m_gameOver != 0 || positions == 0)
	{
		return;
	}
	float behind = 0.0f;
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar != 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
		if (racer != 0 && racer->m_pRacerStats != 0
			&& !(behind < racer->m_pRacerStats->GetCurrentTrackDistance(1)))
		{
			behind = racer->m_pRacerStats->GetCurrentTrackDistance(1);
		}
	}
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || RaceHandler::m_iNumCarsInRace <= i) ? 0 : RaceHandler::m_ppCar[i];
		float score;
		if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
		{
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0 && stats->GetIsMyRaceComplete() != 0 && RaceHandler::GetIsFinished(i) == 0
				&& (racer->m_statusController.m_activeStatusMask & ::status_Ghost) == 0)
			{
				m_finishers[m_numFinishers] = i;
				racer->m_pRacerStats->m_finishTime = static_cast<float>(m_numFinishers);
				++m_numFinishers;
			}
			const float raceTime = RaceHandler::m_RaceTime.m_fTime;
			score = m_scores[i];
			if ((racer->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) == 0)
			{
				score = ((raceTime + raceTime + racer->m_pRacerStats->GetCurrentTrackDistance(1)) - behind) + score;
			}
		}
		else if (m_useLaps == 0)
		{
			score = m_scores[i];
		}
		else
		{
			const RacerStats* const stats = racer->m_pRacerStats;
			score = static_cast<float>(stats->m_lives) + static_cast<float>(static_cast<int>(stats->m_laps));
		}
		positions[i].m_racer = i;
		positions[i].m_key = score;
	}
	qsort(positions, static_cast<size_t>(count), 8, RacePositionCompare);
	// the queued finishers go to the front, the first queued last so it ends up first
	for (unsigned int f = m_numFinishers; f != 0; --f)
	{
		const int finisher = m_finishers[f - 1];
		for (int i = 0; i < count; ++i)
		{
			if (positions[i].m_racer == finisher)
			{
				const RacePosition moved = positions[i];
				for (; i != 0; --i)
				{
					positions[i] = positions[i - 1];
				}
				positions[0] = moved;
				break;
			}
		}
	}
	for (unsigned int f = 0; f < m_numFinishers; ++f)
	{
		const int finisher = m_finishers[f];
		if (RaceHandler::GetIsFinished(finisher) == 0)
		{
			RaceHandler::AddFinisher(finisher, ::eFinishReason_Finished);
		}
	}
	for (int i = 0; i < count; ++i)
	{
		const int index = positions[i].m_racer;
		if (RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[index] != 0)
		{
			RacerStats* const stats = RaceHandler::m_ppCar[index]->m_pRacerStats;
			if (stats != 0)
			{
				stats->m_position = i;
			}
		}
	}
}

void Race_GameTypeBattle::UpdateFinishers()
{
	for (int place = 0; place < RaceHandler::m_iNumActiveRacers; ++place)
	{
		Racer* const racer = RaceHandler::GetCar(RaceHandler::m_pRacePositions[place].m_racer);
		if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
		{
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI &&
				control != EControlType_Remote &&
				racer->m_pRacerStats->m_lives == static_cast<unsigned int>(m_Lives) &&
				racer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Ax Battler", 1, 0);
			}
		}
		racer->m_pRacerStats->m_finishTime = static_cast<float>(place);
	}
	for (int place = 0; place < RaceHandler::m_iNumActiveRacers; ++place)
	{
		const int index = RaceHandler::m_pRacePositions[place].m_racer;
		unsigned int reason = 1;
		if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
		{
			const Racer* const racer = RaceHandler::GetCar(index);
			const RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0 && stats->m_lives == 0)
			{
				reason = 3;
			}
		}
		RaceHandler::AddFinisher(index, static_cast<::eFinishReason>(reason));
	}
}

void Race_GameTypeBattle::UpdateGameOverCheck()
{
	if (m_completeDelay > 0.0f)
	{
		// the delayed completion is counting down
		m_completeDelay -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_completeDelay <= 0.0f)
		{
			SendNetMessage_RaceModeEvent(m_lastRacerWithLives, ::eRaceModeEvent_GameWon, 0, 0);
			m_completeDelay = 0.0f;
		}
		return;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	int withLives = 0;
	int stillPlaying = 0;
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const RacerStats* const stats = racer->m_pRacerStats;
		if (stats != 0 && stats->m_lives != 0 &&
			(racer->m_statusController.m_activeStatusMask & kRacerFlags_Eliminated) == 0)
		{
			m_lastRacerWithLives = i;
			++withLives;
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI &&
				(RaceHandler::m_pCurrentEvent->m_nameHash != HASH_BattleRace || static_cast<char>(RaceHandler::GetIsFinished(i)) == 0))
			{
				++stillPlaying;
			}
		}
	}

	if (m_useLaps == 0)
	{
		if (stillPlaying == 0)
		{
			SendNetMessage_RaceModeEvent(m_lastRacerWithLives, kModeEvent_CompletedDelay, 0, 0);
			return;
		}
		if (stillPlaying == 1 && withLives == 1 && RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
		{
			SendNetMessage_RaceModeEvent(m_lastRacerWithLives, ::eRaceModeEvent_GameWon, 0, 0);
		}
	}
	else
	{
		if (m_timeLeft <= 0.0f)
		{
			SendNetMessage_RaceModeEvent(m_lastRacerWithLives, ::eRaceModeEvent_GameWon, 0, 0);
			m_timer = 0.0f;
			return;
		}
		if (m_timeLeft < 30.99f)
		{
			m_timer = m_timeLeft;
		}
	}
}

void Race_GameTypeBattle::UpdateLastManStanding(float dt)
{
	if (RaceHandler::m_eGameResult != 0)
	{
		return;
	}
	int alive = 0;
	int survivor = 0;
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const RacerStats* const stats = racer->m_pRacerStats;
		if (stats != 0 && stats->m_lives != '\0' && (racer->m_statusController.m_activeStatusMask & 0x6000000) == 0 &&
			racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI)
		{
			++alive;
			survivor = i;
		}
	}
	if (m_useLaps == 0)
	{
		if (alive == 0)
		{
			m_timer = 0.0f;
		}
		else if (alive == 1)
		{
			if (RaceHandler::m_pCurrentEvent->m_nameHash != HASH_BattleRace)
			{
				if (static_cast<float>(m_LastManTime) == m_timer)
				{
					RaceHandler::GetCar(survivor)->HandleScoringMessage(HASH_Score_BattleLastmanstanding, 0, 1);
					SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
					const unsigned int text = Hash("LAST_MAN_STANDING");
					const unsigned int scene = Hash("HUD_OVERLAY_SCENE");
					const char* const message = scenes->GetTextString(scene, text);
					Race_GameTypeBase::ShowGlobalText(message, g_Battle_LastManTextTime, 0, 0);
				}
				const float left = m_timer - dt;
				m_timer = left;
				if (left <= 0.0f)
				{
					RaceHandler::GetCar(survivor)->HandleScoringMessage(HASH_Score_EndingBattleSolesurvivor, 0, 1);
					m_timer = 0.0f;
					if (!Network_IsNetworkGame() || Network_AmIHost())
					{
						Race_GameTypeBase::SendNetMessage_RaceModeEvent(survivor, ::eRaceModeEvent_GameWon, 0, 0);
					}
				}
			}
		}
		else
		{
			m_timer = static_cast<float>(m_LastManTime);
		}
	}
	if (m_timer > 0.0f && m_timer < static_cast<float>(m_LastManTime))
	{
		for (int i = 0; i < numRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer == 0 || racer->m_view == Racer::kNoView)
			{
				continue;
			}
			if (m_shown == 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
			}
			const HUD::MsgParam clock[4] = { HUD::MsgParam(m_timer), HUD::MsgParam(0.0f), HUD::MsgParam(0.0f), HUD::MsgParam(HUD::TimerFormat_Floor) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view,
				clock, 4);
		}
		m_shown = 1;
		return;
	}
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_view != Racer::kNoView && m_shown != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, racer->m_view, 0, 0);
		}
	}
	m_shown = 0;
}

void Race_GameTypeBattle::CompletedDelay()
{
	RaceHandler::UpdateCurrentPositions();
	OnFinalPositionsUpdated();
	UpdateFinishers();
	m_gameOver = 1;

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}

		racer->m_statusController.SetStatus(::status_GameModeFlag, kStatusForever);
		RacerLives* const lives = static_cast<RacerLives*>(
			racer->m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			lives->Disable();
		}
		RacerMarkers::RacerMarkerService* const markers =
			static_cast<RacerMarkers::RacerMarkerService*>(racer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (markers != 0)
		{
			markers->m_suppressed = 1;
		}
			if (static_cast<int>(racer->m_view) >= 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POWERUP_HIDE, racer->m_view, 0, 0);
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BATTLE_HIDE, racer->m_view, 0, 0);
			}
	}

	if (m_ghostCollisions != 0)
	{
		RemoveGhosts();
	}
	m_completeDelay = 1.5f;
}

void Race_GameTypeBattle::Completed()
{
	if (m_gameOver == 0)
	{
		RaceHandler::UpdateCurrentPositions();
		OnFinalPositionsUpdated();
		UpdateFinishers();
		m_gameOver = 1;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}

		racer->m_statusController.SetStatus(::status_GameModeFlag, kStatusForever);
		racer->m_statusController.ClearStatus(::status_Immune);
		VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
		if (model != 0)
		{
			model->Enable(1, 1);
		}
		RacerLives* const lives = static_cast<RacerLives*>(
			racer->m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			lives->Disable();
		}
			if (static_cast<int>(racer->m_view) >= 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POWERUP_HIDE, racer->m_view, 0, 0);
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BATTLE_HIDE, racer->m_view, 0, 0);
			}
	}

	m_finished = 1;
	if (m_ghostCollisions != 0)
	{
		RemoveGhosts();
	}
}

void Race_GameTypeBattle::UpdateHUD(unsigned int reset)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		if (reset != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BATTLE_RESET, racer->m_view, 0, 0);
		}
		const HUD::MsgParam on(1);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, racer->m_view, &on, 1);
		const RacerStats* const stats = racer->m_pRacerStats;
		if (stats == 0)
		{
			continue;
		}
		unsigned char lives = stats->m_lives;
		unsigned char limit = stats->m_startLives;
		const unsigned int ghost = racer->m_statusController.m_activeStatusMask & ::status_Ghost;
		if (ghost != 0)
		{
			lives = stats->m_ghostLives;
			limit = m_ghostLives;
		}
		const HUD::MsgParam panel[5] = { HUD::MsgParam(static_cast<int>(lives)), HUD::MsgParam(static_cast<int>(limit)),
			HUD::MsgParam(m_useLaps), HUD::MsgParam(reset == 0), HUD::MsgParam(static_cast<int>(ghost)) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BATTLE_SET_LIVES, racer->m_view, panel, 5);
		if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace && lives != 0)
		{
			const HUD::MsgParam which(racer);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_BATTLE_SET_BIG_ICON, racer->m_view, &which, 1);
		}
	}
}

void Race_GameTypeBattle::StartSetupLoad()
{
	const char* const tuning = RaceHandler::m_pCurrentEvent->m_nameHash != HASH_BattleRace ? g_Battle_ArenaTuningFile : g_Battle_RaceTuningFile;
	if (ResourceManager::FileExists(SlStringT<char>(tuning)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(tuning));
	}
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>("BattleArena.bnk"), ::eResourceType_SoundBank, false);
}

void Race_GameTypeBattle::SetupLoadInit()
{
	ExcelData excel;
	const char* tuning = g_Battle_ArenaTuningFile;
	const char* sheet = "BattleArena_Events";
	if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
	{
		tuning = g_Battle_RaceTuningFile;
		sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
		if (sheet == 0)
		{
			sheet = "BattleRace_1_Tuning";
			const int event = GetWTEventId();
			if (event != -1)
			{
				sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
			}
		}
	}
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(tuning));
	if (data == 0)
	{
		return;
	}
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	PopulateSetup(&excel, sheet, g_GameConfig.m_difficulty);
}

void Race_GameTypeBattle::ResetRacers()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}

		if (RaceHandler::m_pCurrentEvent->m_nameHash != HASH_BattleRace)
		{
			// planes fight a dogfight
			m_useLaps = racer->m_driveMode == ::eDriveMode_Plane;
		}

		racer->m_statusController.ClearStatus(::status_GameModeFlag);
		racer->m_statusController.ClearStatus(::status_Immune);

		RacerMarkers::RacerMarkerService* const markers =
			static_cast<RacerMarkers::RacerMarkerService*>(racer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (markers != 0)
		{
			markers->m_suppressed = 0;
			markers->m_showLaps = 1;
			markers->m_useLaps = m_useLaps;
		}

		RacerLives* const lives = static_cast<RacerLives*>(
			racer->m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			racer->m_pRacerStats->m_startLives = static_cast<unsigned char>(m_useLaps != 0 ? m_DogFightLives : m_Lives);
			racer->m_pRacerStats->m_lives = static_cast<unsigned char>(m_useLaps != 0 ? m_DogFightLives : m_Lives);
			lives->Enable(m_useLaps != 0 ? 0.0f : static_cast<float>(m_InvulnerableTime));
		}
		racer->SetEnabled(1);
	}

	UpdateHUD(1);
	HideAllEliminatedSwipes();
	m_racersReset = 1;
}

void Race_GameTypeBattle::OnCustomForceFinish()
{
	if (m_gameOver == 0)
	{
		RaceHandler::UpdateCurrentPositions();
		OnFinalPositionsUpdated();
		UpdateFinishers();
		m_gameOver = 1;
	}
	RemoveGhosts();
}

void Race_GameTypeBattle::ModeUpdate(float dt)
{
	if (m_racersReset == 0)
	{
		ResetRacers();
	}
	if ((!Network_IsNetworkGame() || Network_AmIHost()) && m_ghostHitTimer > 0.0f)
	{
		m_ghostHitTimer -= dt;
	}
	if (m_runState != kGameTypeState_Running)
	{
		return;
	}
	UpdateHUD(0);
	if (m_timeLeft > 0.0f)
	{
		m_timeLeft -= dt;
		if (m_timeLeft <= 0.0f)
		{
			m_timeLeft = 0.0f;
		}
	}
	UpdateLastManStanding(dt);
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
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
		RacerStats* const stats = racer->m_pRacerStats;
		if (stats == 0)
		{
			continue;
		}
		float& timer = stats->m_surviveTime;
		if ((racer->m_statusController.m_activeStatusMask & 0x2000000) == 0)
		{
			if (static_cast<char>(RaceHandler::GetIsFinished(i)) == 0)
			{
				m_scores[i] = RaceHandler::m_RaceTime.m_fTime;
			}
			if (0.0f > timer)
			{
				timer = 0.0f;
			}
			else
			{
				timer += dt;
			}
		}
		else if (0.0f < timer)
		{
			timer = 0.0f;
		}
		else
		{
			timer -= dt;
		}
	}
}

void Race_GameTypeBattle::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		Completed();
		break;
	case kModeEvent_CompletedDelay:
		CompletedDelay();
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void PopulateGhostHashes()
{
	g_GhostHashes[Hash("aiai")] = HASH_aiai_Ghosted;
	g_GhostHashes[Hash("avatar")] = HASH_avatar_Ghosted;
	g_GhostHashes[Hash("alexkidd")] = HASH_alexkidd_Ghosted;
	g_GhostHashes[Hash("amigo")] = HASH_amigo_Ghosted;
	g_GhostHashes[Hash("amy")] = HASH_amy_Ghosted;
	g_GhostHashes[Hash("bdjoe")] = HASH_bdjoe_Ghosted;
	g_GhostHashes[Hash("beat")] = HASH_beat_Ghosted;
	g_GhostHashes[Hash("danicapatrick")] = HASH_danicapatrick_Ghosted;
	g_GhostHashes[Hash("eggman")] = HASH_eggman_Ghosted;
	g_GhostHashes[Hash("footballmanager")] = HASH_footballmanager_Ghosted;
	g_GhostHashes[Hash("gilius")] = HASH_gilius_Ghosted;
	g_GhostHashes[Hash("gum")] = HASH_gum_Ghosted;
	g_GhostHashes[Hash("joemusashi")] = HASH_joemusashi_Ghosted;
	g_GhostHashes[Hash("knuckles")] = HASH_knuckles_Ghosted;
	g_GhostHashes[Hash("meemee")] = HASH_meemee_Ghosted;
	g_GhostHashes[Hash("metalsonic")] = HASH_metalsonic_Ghosted;
	g_GhostHashes[Hash("mii")] = HASH_mii_Ghosted;
	g_GhostHashes[Hash("nights")] = HASH_nights_Ghosted;
	g_GhostHashes[Hash("pudding")] = HASH_pudding_Ghosted;
	g_GhostHashes[Hash("reala")] = HASH_reala_Ghosted;
	g_GhostHashes[Hash("segabot")] = HASH_segabot_Ghosted;
	g_GhostHashes[Hash("shadow")] = HASH_shadow_Ghosted;
	g_GhostHashes[Hash("shogun")] = HASH_shogun_Ghosted;
	g_GhostHashes[Hash("sonic")] = HASH_sonic_Ghosted;
	g_GhostHashes[Hash("tails")] = HASH_tails_Ghosted;
	g_GhostHashes[Hash("teamfortress")] = HASH_teamfortress_Ghosted;
	g_GhostHashes[Hash("ulala")] = HASH_ulala_Ghosted;
	g_GhostHashes[Hash("vyse")] = HASH_vyse_Ghosted;
	g_GhostHashes[Hash("wreckitralph")] = HASH_wreckitralph_Ghosted;
	{
		unsigned int& value = g_GhostHashes[Hash("winter")];
		value = Hash("winter_Ghosted");
	}
	{
		unsigned int& value = g_GhostHashes[Hash("summer")];
		value = Hash("summer_Ghosted");
	}
	{
		unsigned int& value = g_GhostHashes[Hash("yogscast")];
		value = Hash("yogscast_Ghosted");
	}
	{
		unsigned int& value = g_GhostHashes[Hash("dragon")];
		value = Hash("dragon_Ghosted");
	}
}

void PopulateResurrectHashes()
{
	g_ResurrectHashes[Hash("aiai")] = HASH_aiai_Resurrected;
	g_ResurrectHashes[Hash("avatar")] = HASH_avatar_Resurrected;
	g_ResurrectHashes[Hash("alexkidd")] = HASH_alexkidd_Resurrected;
	g_ResurrectHashes[Hash("amigo")] = HASH_amigo_Resurrected;
	g_ResurrectHashes[Hash("amy")] = HASH_amy_Resurrected;
	g_ResurrectHashes[Hash("bdjoe")] = HASH_bdjoe_Resurrected;
	g_ResurrectHashes[Hash("beat")] = HASH_beat_Resurrected;
	g_ResurrectHashes[Hash("danicapatrick")] = HASH_danicapatrick_Resurrected;
	g_ResurrectHashes[Hash("eggman")] = HASH_eggman_Resurrected;
	g_ResurrectHashes[Hash("footballmanager")] = HASH_footballmanager_Resurrected;
	g_ResurrectHashes[Hash("gilius")] = HASH_gilius_Resurrected;
	g_ResurrectHashes[Hash("gum")] = HASH_gum_Resurrected;
	g_ResurrectHashes[Hash("joemusashi")] = HASH_joemusashi_Resurrected;
	g_ResurrectHashes[Hash("knuckles")] = HASH_knuckles_Resurrected;
	g_ResurrectHashes[Hash("meemee")] = HASH_meemee_Resurrected;
	g_ResurrectHashes[Hash("metalsonic")] = HASH_metalsonic_Resurrected;
	g_ResurrectHashes[Hash("mii")] = HASH_mii_Resurrected;
	g_ResurrectHashes[Hash("nights")] = HASH_nights_Resurrected;
	g_ResurrectHashes[Hash("pudding")] = HASH_pudding_Resurrected;
	g_ResurrectHashes[Hash("reala")] = HASH_reala_Resurrected;
	g_ResurrectHashes[Hash("segabot")] = HASH_segabot_Resurrected;
	g_ResurrectHashes[Hash("shadow")] = HASH_shadow_Resurrected;
	g_ResurrectHashes[Hash("shogun")] = HASH_shogun_Resurrected;
	g_ResurrectHashes[Hash("sonic")] = HASH_sonic_Resurrected;
	g_ResurrectHashes[Hash("tails")] = HASH_tails_Resurrected;
	g_ResurrectHashes[Hash("teamfortress")] = HASH_teamfortress_Resurrected;
	g_ResurrectHashes[Hash("ulala")] = HASH_ulala_Resurrected;
	g_ResurrectHashes[Hash("vyse")] = HASH_vyse_Resurrected;
	g_ResurrectHashes[Hash("wreckitralph")] = HASH_wreckitralph_Resurrected;
	{
		unsigned int& value = g_ResurrectHashes[Hash("winter")];
		value = Hash("winter_Resurrected");
	}
	{
		unsigned int& value = g_ResurrectHashes[Hash("summer")];
		value = Hash("summer_Resurrected");
	}
	{
		unsigned int& value = g_ResurrectHashes[Hash("yogscast")];
		value = Hash("yogscast_Resurrected");
	}
	{
		unsigned int& value = g_ResurrectHashes[Hash("dragon")];
		value = Hash("dragon_Resurrected");
	}
}

void PopulateYouHitHashes()
{
	g_YouHitHashes[Hash("aiai")] = HASH_aiai_YouHit;
	g_YouHitHashes[Hash("avatar")] = HASH_avatar_YouHit;
	g_YouHitHashes[Hash("alexkidd")] = HASH_alexkidd_YouHit;
	g_YouHitHashes[Hash("amigo")] = HASH_amigo_YouHit;
	g_YouHitHashes[Hash("amy")] = HASH_amy_YouHit;
	g_YouHitHashes[Hash("bdjoe")] = HASH_bdjoe_YouHit;
	g_YouHitHashes[Hash("beat")] = HASH_beat_YouHit;
	g_YouHitHashes[Hash("danicapatrick")] = HASH_danicapatrick_YouHit;
	g_YouHitHashes[Hash("eggman")] = HASH_eggman_YouHit;
	g_YouHitHashes[Hash("footballmanager")] = HASH_footballmanager_YouHit;
	g_YouHitHashes[Hash("gilius")] = 0x350DD56A;
	g_YouHitHashes[Hash("gum")] = HASH_gum_YouHit;
	g_YouHitHashes[Hash("joemusashi")] = HASH_joemusashi_YouHit;
	g_YouHitHashes[Hash("knuckles")] = HASH_knuckles_YouHit;
	g_YouHitHashes[Hash("meemee")] = HASH_meemee_YouHit;
	g_YouHitHashes[Hash("metalsonic")] = HASH_metalsonic_YouHit;
	g_YouHitHashes[Hash("mii")] = HASH_mii_YouHit;
	g_YouHitHashes[Hash("nights")] = HASH_nights_YouHit;
	g_YouHitHashes[Hash("pudding")] = HASH_pudding_YouHit;
	g_YouHitHashes[Hash("reala")] = HASH_reala_YouHit;
	g_YouHitHashes[Hash("segabot")] = 0x409BBF0F;
	g_YouHitHashes[Hash("shadow")] = HASH_shadow_YouHit;
	g_YouHitHashes[Hash("shogun")] = HASH_shogun_YouHit;
	g_YouHitHashes[Hash("sonic")] = HASH_sonic_YouHit;
	g_YouHitHashes[Hash("tails")] = HASH_tails_YouHit;
	g_YouHitHashes[Hash("teamfortress")] = HASH_teamfortress_YouHit;
	g_YouHitHashes[Hash("ulala")] = HASH_ulala_YouHit;
	g_YouHitHashes[Hash("vyse")] = HASH_vyse_YouHit;
	g_YouHitHashes[Hash("wreckitralph")] = HASH_wreckitralph_YouHit;
	{
		unsigned int& value = g_YouHitHashes[Hash("winter")];
		value = Hash("winter_YouHit");
	}
	{
		unsigned int& value = g_YouHitHashes[Hash("summer")];
		value = Hash("summer_YouHit");
	}
	{
		unsigned int& value = g_YouHitHashes[Hash("yogscast")];
		value = Hash("yogscast_YouHit");
	}
	{
		unsigned int& value = g_YouHitHashes[Hash("dragon")];
		value = Hash("dragon_YouHit");
	}
}

Race_GameTypeBattle::Race_GameTypeBattle()
{
	PopulateYouHitHashes();
	PopulateResurrectHashes();
	PopulateGhostHashes();
	m_lastRacerWithLives = 0;
	m_racersReset = 0;
	m_gameOver = 0;
}

void Race_GameTypeBattle::RaceEventInterface(int player, int event, int param, void*)
{
	Racer* const racer = RaceHandler::GetCar(player);
	if (racer == 0)
	{
		return;
	}
	char name[64];
	char text[256];
	switch (event)
	{
	case kBattleEvent_Eliminated:
	{
		const char* const format = ::GetSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("BATTLE_ELIMINATED"));
		GetPlayerName(player, name);
		sprintf_s(text, 0x100, format != 0 ? format : "", name);
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const other = RaceHandler::GetCar(i);
			if (other == 0 || other->m_view == Racer::kNoView || !other->IsHumanControlled() ||
				(other->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0 || i == player)
			{
				continue;
			}
			SlStringT<char> upper(text);
			upper.SetToUpper();
			const HUD::MsgParam message[4] = { HUD::MsgParam(upper.AsChar()), HUD::MsgParam(g_Battle_LastManTextTime), HUD::MsgParam(0), HUD::MsgParam(0) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POPUP_QUEUE_STRING, other->m_view,
				message, 4);
		}
		if (racer->IsUnderAiControl())
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Elim_Rival"), 0, 0);
		}
		else
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Elim_Player"), 0, 0);
		}
		if (m_useLaps != 0)
		{
			ExplodeRacer(racer);
			SlowdownSeverity severity;
			severity.m_value = SlowdownSeverity::kSeverity_Heavy;
			WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
			racer->RequestRespot(RespotReason_Crashed, ::eDriveMode_Any, 0xFFFFFFFF);
		}
		else
		{
			PlayerEliminated(player, ::eFinishReason_Eliminated);
		}
		break;
	}
	case kBattleEvent_Ghosted:
	case kBattleEvent_GhostedByHit:
	{
		if (racer->IsHumanControlled() && racer->m_pUser != 0 && racer->m_pUser->HasPassedTutorial(TUTORIAL_BATTLE_GHOST) == 0)
		{
			racer->m_pUser->ActivateTutorial(TUTORIAL_BATTLE_GHOST, 6.0f, 1);
		}
		int ghosts = 0;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			const Racer* const other = RaceHandler::GetCar(i);
			if (other != 0 && other->m_pRacerStats != 0 &&
				(other->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) != 0)
			{
				++ghosts;
			}
		}
		if (ghosts < RaceHandler::m_iNumActiveRacers - 1)
		{
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const char* const format = scenes->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("BATTLE_GHOSTED"));
			GetPlayerName(player, name);
			sprintf_s(text, 0x100, format != 0 ? format : "", name);
			ShowMessageText(text, g_Battle_LastManTextTime, -1, 0, 0, 1);
		}
		if (racer->m_view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POWERUP_HIDE, racer->m_view, 0, 0);
		}
		Announcer::PlayAnnouncerShout(g_GhostHashes[racer->m_pRacerInfo->m_hash], 0, 1000, 2000);
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_GM_Battle_Ghost"), 0, 0);
		break;
	}
	case kBattleEvent_Hit:
	{
		if (param == -1)
		{
			return;
		}
		Racer* const hitter = RaceHandler::GetCar(param);
		if (hitter == 0)
		{
			return;
		}
		SMS::MsgParam victim(player);
		if (racer->m_pRacerStats->m_lives == '\0')
		{
			if (RaceHandler::m_pCurrentEvent->m_nameHash == HASH_BattleRace)
			{
				hitter->HandleScoringMessage(HASH_Score_BattleTakedown, &victim, 1);
			}
			if (hitter->m_pRacerStats != 0)
			{
				hitter->m_pRacerStats->m_laps += m_DogFightLives;
			}
		}
		else
		{
			hitter->HandleScoringMessage(HASH_Score_BattleHit, &victim, 1);
			const unsigned int out = racer->m_statusController.m_activeStatusMask & ::status_Eliminated;
			if (out == 0)
			{
				ShowMessageText(::GetSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("BATTLE_LIFE_LOST")),
					g_Battle_HitTextTime, player, 0, 0, 1);
			}
			if (player != param && out == 0)
			{
				const char* const format = ::GetSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("BATTLE_HIT"));
				GetPlayerName(player, name);
				sprintf_s(text, 0x100, format != 0 ? format : "", name);
				ShowMessageText(text, g_Battle_HitTextTime, param, 0, 0, 1);
				if (hitter->IsHumanControlled())
				{
					Announcer::PlayAnnouncerShout(g_YouHitHashes[racer->m_pRacerInfo->m_hash], 0, 1000, 2000);
				}
			}
		}
		if ((hitter->m_statusController.m_activeStatusMask & ::status_Ghost) != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_GM_Battle_LifeGhost"), 0, 0);
		}
		else
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_GM_Battle_LifeNormal"), 0, 0);
		}
		break;
	}
	case kBattleEvent_Resurrected:
	{
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		const char* const format = scenes->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("BATTLE_RESURRECT"));
		GetPlayerName(player, name);
		sprintf_s(text, 0x100, format != 0 ? format : "", name);
		ShowGlobalText(text, g_Battle_LastManTextTime, 0, 0);
		Announcer::PlayAnnouncerShout(g_ResurrectHashes[racer->m_pRacerInfo->m_hash], 0, 1000, 2000);
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_GM_Battle_ReSpawn"), 0, 0);
		break;
	}
	case kBattleEvent_Score:
		if (racer->IsLocallyControlled())
		{
			int score = param;
			if (score == -1)
			{
				score = -500;
			}
			else if (score == 0)
			{
				score = 1000;
			}
			racer->SendNetMessage_Score(racer, score);
		}
		break;
	}
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeBattle::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeBattle::Init()
{
	Reset();
}
