#include "Libraries/Race/Source/WTEventInfo.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Overtake.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Traffic.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include <stdlib.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameDatabase.h"
#include "ScoringMoveService.h"
#include "GameEffectsManager.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/User.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SePtrBase.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/GameState_ShowCountdown.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "RaceHandlerObject.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Track.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include <stdio.h>
#include <string.h>
#include "WaveDef.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include <float.h>
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the trailing members (from the row spacing on) are left to zero
OvertakeSetup Race_GameTypeOvertake::m_Setup = { 30, 200, _mm_setr_ps(0.7f, 1.5f, 1.6f, 0.0f), 44.735146f, 1.0f, 2.0f, 3.0f, 4.0f, 30.0f, 1.0f, 0.2f, 0 };  // 0x00B891B0

namespace
{
	const unsigned int kMiniMapIcon_Marker = 0xCD35B241;

	// members
	const int kNumTraffic = 0x80;
	const int kNumMarkerNodes = 16;

	// Guessed: the names.
	enum
	{
		kEvent_Crash = 0x041469DD,
		kEvent_Checkpoint = 0x19839674
	};

	const unsigned int kNumTrafficCars = 128;

	const unsigned int kText_TargetsLeft = 0x88A4B3C4;

	const int kNumLoudTraffic = 4;

	struct TrafficSortEntry
	{
		Traffic* traffic;
		float distanceSquared;
	};

	int __cdecl CompareTrafficDistance(const void* a, const void* b)       // 0x0077AE60
	{
		const TrafficSortEntry* const ea = static_cast<const TrafficSortEntry*>(a);
		const TrafficSortEntry* const eb = static_cast<const TrafficSortEntry*>(b);
		if (ea->distanceSquared > eb->distanceSquared)
		{
			return 1;
		}
		if (ea->distanceSquared < eb->distanceSquared)
		{
			return -1;
		}
		return 0;
	}
}

static const char* SetupSpreadsheetOT = "GameData\\Overtake_Tuning.dat"; // 0x00B89188  "GameData\\Overtake_Tuning.dat"
static const char* WavesSpreadsheetOT = "GameData\\Overtake_Waves.dat";     // 0x00B8918C
static const char* OvertakeSounds = "Overtake.bnk";                   // 0x00B89190  "Overtake.bnk"

// The mode's update while racing (situation above 2, run state 5, game not over). Per racer still
// racing: the traffic attack tutorial (0x11) shown after two seconds to a lone human who has not
// passed it; the target reached once no traffic car of the racer's current wave (its score) is
// left for it to pass (the wave's time added, the score up, the "clean" or "crashed" text, the
// link effect and Play_TargetReached); the HUD (the intro once, then the times and the targets
// left); and the clock running down, a racer out of time finishing (reason 2) and hearing
// TargetFailed. With no time left for anyone the mode-complete event is sent.

void Race_GameTypeOvertake::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const sheet = data->GetWorksheet(sheetName);
	if (sheet == 0)
	{
		return;
	}
	Column* const column = sheet->GetColumnByIndex(columnIndex);
	if (column == 0)
	{
		return;
	}

	m_Setup.m_timeLimit = column->GetInt("Time_Limit", 0);
	m_Setup.m_targetScore = column->GetInt("Target_Score", 0);
	m_Setup.m_trafficSpeed = column->GetFloat("Traffic_Speed", 0.0f);
	m_Setup.m_weaveSpeed = column->GetFloat("Weave_Speed", 0.0f);
	m_Setup.m_blockSpeed = column->GetFloat("Block_Speed", 0.0f);
	m_Setup.m_timeBonusNormal = static_cast<float>(column->GetInt("Time_Bonus_Normal", 0));
	m_Setup.m_timeBonusBlocker = static_cast<float>(column->GetInt("Time_Bonus_Blocker", 0));
	m_Setup.m_timeBonusWeaver = static_cast<float>(column->GetInt("Time_Bonus_Weaver", 0));
	m_Setup.m_timeBonusLink = static_cast<float>(column->GetInt("Time_Bonus_Link", 0));
	m_Setup.m_removeDistance = static_cast<float>(column->GetInt("Remove_Distance", 0));
	m_Setup.m_waves = column->GetInt("Waves", 0);
	m_Setup.m_rowSpacing = column->GetFloat("Row_Spacing", 0.0f);
}

void Race_GameTypeOvertake::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions == 0)
	{
		return;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		float distance = racer->m_pRacerStats->GetCurrentTrackDistance(1);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Ghost) != 0)
		{
			distance = 1.0f;
		}
		positions[i].m_racer = i;
		positions[i].m_key = distance;
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);

	// flag the racer in last place
	const Racer* const last = RaceHandler::GetCar(positions[numRacers - 1].m_racer);
	if (last != 0)
	{
		last->m_pRacerStats->m_isLast = 1;
	}
}

// TrafficAudio: the active traffic cars are sorted by their squared distance from the first car
// (inactive ones last) and only the four nearest play their engine at full detail.
void Race_GameTypeOvertake::TrafficAudio()
{
	TrafficSortEntry sorted[kNumTraffic];
	for (int i = 0; i < kNumTraffic; ++i)
	{
		Traffic* const traffic = m_traffic[i];
		sorted[i].distanceSquared = FLT_MAX;
		sorted[i].traffic = traffic;
		if (traffic->m_active != 0)
		{
			const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(traffic->m_frame.row[3]);
			sorted[i].distanceSquared =
				SlSimdMath::LengthSq3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(RaceHandler::GetCar(0)->GetPhysPosition())).X();
		}
	}
	qsort(sorted, kNumTraffic, sizeof(TrafficSortEntry), CompareTrafficDistance);
	for (int i = 0; i < kNumTraffic; ++i)
	{
		if (sorted[i].traffic->m_active != 0)
		{
			sorted[i].traffic->PlayEngineAudio(i < kNumLoudTraffic);
		}
	}
}

unsigned int Race_GameTypeOvertake::Succeeded(int racerIndex)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}

	// the racer (or any racer for -1) reached the target score
	for (int i = racerIndex != -1 ? racerIndex : 0;
		i < (racerIndex != -1 ? racerIndex + 1 : RaceHandler::m_iNumActiveRacers); ++i)
	{
		if (m_Setup.m_targetScore <= RaceHandler::GetCar(i)->m_pRacerStats->m_score)
		{
			return 1;
		}
	}
	return 0;
}

void Race_GameTypeOvertake::AddTime(int racerIndex, int seconds)
{
	if (seconds < 1)
	{
		seconds = 4;
	}

	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer == 0 || (racer->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0 ||
		static_cast<char>(RaceHandler::GetIsFinished(racerIndex)) != 0)
	{
		return;
	}

	HUD::MsgParam params[2] = { HUD::MsgParam(static_cast<float>(seconds)) };
	float* const timeLeft = m_timeLeft;
	float* const longest = m_longestTime;
	const float total = params[0].m_float + timeLeft[racerIndex];
	timeLeft[racerIndex] = total;
	if (longest[racerIndex] < total)
	{
		longest[racerIndex] = total;
	}

	const int control = racer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		// "+N seconds" on the player's HUD
		params[1].m_float = 1.0f;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_SET_TIMER, racer->m_view, params, 2);
	}
}

Traffic* Race_GameTypeOvertake::GetLeadingTraffic()
{
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	float furthest = 0.0f;
	Traffic* leader = 0;
	for (int i = 0; i < kNumTraffic; ++i)
	{
		Traffic* const car = m_traffic[i];
		if (car->m_active != 0)
		{
			const float along = car->GetTrackDistEX(car->m_tracker.GetTrackDist());
			const float distance = static_cast<float>(car->m_lap + 2) * trackLength + along;
			if (distance > furthest)
			{
				leader = car;
				furthest = distance;
			}
		}
	}
	return leader;
}

int Race_GameTypeOvertake::GetFreeTraffic()
{
	// an unused car, else the one furthest behind
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	float nearest = trackLength * 10.0f;
	int best = -1;
	for (int i = 0; i < kNumTraffic; ++i)
	{
		if (m_traffic[i]->m_active == 0)
		{
			return i;
		}
		Traffic* const traffic = m_traffic[i];
		const float along = traffic->GetTrackDistEX(traffic->m_tracker.GetTrackDist());
		const float distance = static_cast<float>(m_traffic[i]->m_lap + 2) * trackLength + along;
		if (distance < nearest)
		{
			best = i;
			nearest = distance;
		}
	}
	return best;
}

int Race_GameTypeOvertake::GetWTCriteria(int racerIndex)
{
	const Racer* racer;
	if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0)
	{
		racer = RaceHandler::m_ppCar[0];
	}
	else
	{
		racer = 0;
	}
	if (racerIndex != -1)
	{
		if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
		{
			return 0;
		}
		racer = RaceHandler::m_ppCar[racerIndex];
	}

	if (racer == 0 || racer->m_pRacerStats == 0)
	{
		return 0;
	}

	if (racerIndex != -1)
	{
		// the best score of the local players counts
		for (int i = 1; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			const Racer* const other = RaceHandler::GetCar(i);
			if (other != 0)
			{
				const int control = other->m_control;
				if (control != EControlType_AI && control != EControlType_RemoteAI &&
					control != EControlType_Remote && other->m_pRacerStats != 0 &&
					other->m_pRacerStats->m_score > racer->m_pRacerStats->m_score)
				{
					racer = other;
				}
			}
		}
	}
	return racer->m_pRacerStats->m_score;
}

unsigned int Race_GameTypeOvertake::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);

	// an icon for every visible marker node
	for (int i = 0; i < kNumMarkerNodes; ++i)
	{
		const SeInstanceTransformNode* const node = m_endMarkers[i].Get();
		if (node != 0)
		{
			const unsigned int flags = node->m_nodeFlags;
			if ((flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate)) == (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate) && (~flags & SeNodeBaseFlag_DisableThisUpdate) != 0 && count < maxItems)
			{
				items[count].m_shown = 1;
				items[count].m_position = node->m_world.row[3];
				items[count].m_icon = kMiniMapIcon_Marker;
				++count;
			}
		}
	}
	return count;
}

// StartSetupLoad reloads the tuning file and the waves spreadsheet and loads the sound bank.
void Race_GameTypeOvertake::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheetOT));
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(WavesSpreadsheetOT));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(OvertakeSounds), ::eResourceType_SoundBank, false);
}

void Race_GameTypeOvertake::RaceEventInterface(int racerIndex, int event, int, void*)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0)
	{
		return;
	}
	if (event == kEvent_Crash)
	{
		m_crashed[racerIndex] = 1;
		m_crashFlags[racerIndex] = 1;
		ScoringMoveService* const move = static_cast<ScoringMoveService*>(racer->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
		if (move != 0)
		{
			move->HandleCrash();
		}
		return;
	}
	if (event != kEvent_Checkpoint || m_gameOverSent != 0)
	{
		return;
	}
	const int lap = racer->m_pRacerStats->m_score;
	const int bonus = m_sequence[lap].m_bonusTime;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		AddTime(i, bonus);
	}
	racer->HandleScoringMessage(HASH_Score_TrafficattackLinkbroken, 0, 1);
	const int control = racer->m_control;
	::User* const user = racer->m_pUser;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
		user != 0)
	{
		if (user->m_tutorialShown == TUTORIAL_TRAFFIC_ATTACK_LINKS)
		{
			user->SetTutorialState(TUTORIAL_TRAFFIC_ATTACK_LINKS, 1);
		}
		const SlStringT<char> sound("Play_BreakLink");
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
	}
	GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_CLOCKPICKUP_01);
	if (effect != 0)
	{
		effect->Reparent(racer->GetEntity(::eVehicleType_Current));
		effect->Restart();
	}
	if (racer->m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Time Extension!", 1, 0);
	}
}

// A racer used a time pickup: the pickup's time bonus (the float value, truncated) is added to the racer's time and the
// racer's pickup count (a byte per racer, by the racer's index) goes up.

void Race_GameTypeOvertake::TimePickupUsed(Racer* racer)
{
	const int index = racer->m_index;
	AddTime(index, static_cast<int>(m_Setup.m_timeBonusLink));
	++m_pickupsUsed[racer->m_index];
}

void Race_GameTypeOvertake::ModeUpdate(float dt)
{
	if (RaceHandler::m_eRaceSituation < ::eRaceSituation_Countdown || m_runState != kGameTypeState_Running || m_gameOverSent != 0)
	{
		return;
	}
	TrafficAudio();
	int timeLeft = 0;
	int introShown = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0 ||
			RaceHandler::GetIsFinished(i))
		{
			continue;
		}
		if (m_trafficTutorialPending != 0 && RaceHandler::GetNumLocalHumanRacers() == 1)
		{
			if (!racer->IsHumanControlled() || racer->m_pUser == 0 || racer->m_pUser->HasPassedTutorial(TUTORIAL_TRAFFIC_ATTACK_LINKS) != 0)
			{
				m_trafficTutorialPending = 0;
			}
			else if (racer->m_pUser->m_tutorialShown == -1)
			{
				if (m_trafficTutorialTimer > 0.0f)
				{
					m_trafficTutorialTimer = m_trafficTutorialTimer - dt;
				}
				else
				{
					racer->m_pUser->ActivateTutorial(TUTORIAL_TRAFFIC_ATTACK_LINKS, 6.0f, 0);
					m_trafficTutorialPending = 0;
				}
			}
			else
			{
				m_trafficTutorialTimer = 2.0f;
			}
		}

		const int score = racer->m_pRacerStats->m_score;
		bool waiting = false;
		for (int t = 0; t < kNumTraffic; ++t)
		{
			const Traffic* const car = m_traffic[t];
			if (car->m_active != 0 && car->m_wave == score && (car->m_passedMask & 1 << i) == 0)
			{
				waiting = true;
				break;
			}
		}
		if (!waiting)
		{
			AddTime(i, m_sequence[score].m_targetTime);
			racer->m_pRacerStats->m_score = score + 1;
			const char* text;
			if (m_crashFlags[i] == 0)
			{
				text = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(HASH_HUD_1PLAYER_P1, HASH_WAVE_CLEARED);
			}
			else
			{
				text = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(HASH_HUD_1PLAYER_P1, HASH_WAVE_PASSED);
			}
			ShowMessageText(text, 1.0f, i, 0, 0, 1);
			m_crashFlags[i] = 0;
			GameEffect* const effect = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_CLOCKPICKUP_01);
			if (effect != 0)
			{
				effect->Reparent(racer->GetEntity(::eVehicleType_Current));
				effect->Restart();
			}
			const SlStringT<char> sound("Play_TargetReached");
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
		}

		const unsigned int view = racer->m_view;
		if (view != Racer::kNoView && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
		{
			if (m_introShown == 0)
			{
				introShown = 1;
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, view, 0, 0);
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, racer->m_view, 0, 0);
			}
			else
			{
				// the time left, the longest time, 0 and "shown"
				const HUD::MsgParam times[4] = { HUD::MsgParam(m_timeLeft[i]), HUD::MsgParam(m_longestTime[i]),
												   HUD::MsgParam(0), HUD::MsgParam(HUD::TimerFormat_Fill) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, view, times, 4);
				HUD::MsgParam left(m_Setup.m_targetScore - racer->m_pRacerStats->m_score);
				if (left.m_int < 0)
				{
					left.m_int = 0;
				}
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, racer->m_view, &left, 1);
				HUD::MsgParam label(static_cast<int>(kText_TargetsLeft));
				if (left.m_int < 2)
				{
					label.m_int = static_cast<int>(HASH_WAVE_FINAL);
				}
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, racer->m_view, &label, 1);
			}
		}

		if (m_timeLeft[i] > 0.0f)
		{
			timeLeft = 1;
			if (!racer->IsInTeleportState(0))
			{
				const float remaining = m_timeLeft[i] - dt;
				m_timeLeft[i] = remaining;
				if (remaining <= 0.0f)
				{
					m_timeLeft[i] = 0.0f;
					if (!Network_IsNetworkGame() || Network_AmIHost())
					{
						SlDebugPrintfNoLevel("Adding Racer %u finisher. ModeUpdate().\n", i);
						RaceHandler::AddFinisher(i, ::eFinishReason_TimeOver);
						SendNetMessage_RaceModeEvent(i, ::eRaceModeEvent_Eliminated, 0, 0);
					}
					const int control = racer->m_control;
					if (control != EControlType_AI && control != EControlType_RemoteAI &&
						control != EControlType_Remote)
					{
						const SlStringT<char> failed("TargetFailed");
						RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(failed, 0, 0);
					}
				}
			}
		}
	}
	if (introShown != 0)
	{
		m_introShown = 1;
	}
	if (timeLeft == 0)
	{
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeOvertake::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

int Race_GameTypeOvertake::WaveSpawn(int waveNumber)
{
	if (waveNumber >= m_Setup.m_targetScore)
	{
		return 0;
	}

	const int step = waveNumber % m_numSequence;
	const int waveIndex = m_sequence[step].m_wave;
	const int waveDistance = m_sequence[step].m_distance;
	if (m_pWaveDefs == 0 || waveIndex >= m_numWaveDefs)
	{
		return 0;
	}

	Traffic* const leader = GetLeadingTraffic();

	for (unsigned int car = 0; car < m_pWaveDefs[waveIndex].m_cars.GetSize(); ++car)
	{
		const WaveCar& def = m_pWaveDefs[waveIndex].m_cars[car];
		const int type = def.m_type;
		const float lane = static_cast<float>(def.m_lane) / 9.0f;
		const float across = lane * 0.8f + 0.1f;
		const float along = static_cast<float>(def.m_row) * m_Setup.m_rowSpacing + static_cast<float>(waveDistance);
		float sideSpeed = 0.0f;
		if (type == Traffic::kKind_Weaver)
		{
			sideSpeed = m_Setup.m_weaveSpeed;
		}
		else if (type == Traffic::kKind_Blocker)
		{
			sideSpeed = m_Setup.m_blockSpeed;
		}

		const int slot = GetFreeTraffic();
		if (slot >= 0)
		{
			m_traffic[slot]->Spawn(type, across, m_Setup.m_trafficSpeed * 0.44707575f, along, leader, sideSpeed, waveNumber);
			m_traffic[slot]->m_link = def.m_link;
			m_traffic[slot]->m_extra = def.m_extra;
		}
	}

	// pair up the cars that share a link number
	for (int i = 0; i < kNumTraffic; ++i)
	{
		if (m_traffic[i]->m_link > 2)
		{
			for (int other = 0; other < kNumTraffic; ++other)
			{
				if (other != i && m_traffic[other]->m_link == m_traffic[i]->m_link)
				{
					m_traffic[i]->m_pLinked = m_traffic[other];
					m_traffic[other]->m_pLinked = m_traffic[i];
					if (m_traffic[i]->m_link == 0x57)
					{
						m_traffic[i]->m_link = 2;
					}
					else
					{
						m_traffic[i]->m_link = 1;
					}
					m_traffic[other]->m_link = 0;
					break;
				}
			}
		}
	}
	return 1;
}

void Race_GameTypeOvertake::UpdateGameOverCheck()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::m_ppCar != 0 && i < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[i] : 0;
		if ((racer->m_statusController.m_activeStatusMask & 0x4000000) != 0)
		{
			continue;
		}
		if (racer->m_pRacerStats->m_score < m_Setup.m_targetScore)
		{
			continue;
		}
		SlDebugPrintfNoLevel("Adding Racer %u finisher. UpdateGameOverCheck().\n", i);
		RaceHandler::AddFinisher(i, ::eFinishReason_Finished);
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			const SlStringT<char> sound("TargetReached");
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
		}
	}
}

Race_GameTypeOvertake::Race_GameTypeOvertake()
{
	m_pWaveDefs = 0;
}

void Race_GameTypeOvertake::DoModeTutorial()
{
	ShowModeInitialTutorial(TUTORIAL_TRAFFIC_ATTACK_101);
}

OvertakeWaveData::~OvertakeWaveData()
{
}

void Race_GameTypeOvertake::Init()
{
	m_phantomDefinition = SeCreateNode<TriggerPhantomDefinitionNode>();
	m_phantomDefinition->m_widthRadius = m_Setup.m_phantomExtents.m128_f32[0];
	m_phantomDefinition->m_height = m_Setup.m_phantomExtents.m128_f32[1];
	m_phantomDefinition->m_depth = m_Setup.m_phantomExtents.m128_f32[2];
	m_phantomDefinition->m_shape = ::eTriggerPhantomShape_Box;
	for (unsigned int i = 0; i < kNumTrafficCars; ++i)
	{
		m_traffic[i] = new (0x10) Traffic();
		m_traffic[i]->Init(m_phantomDefinition->m_uid, 0);
	}
}

OvertakeWaveData::OvertakeWaveData()
{
}

// With the mode's nodes on, the markers it has not got yet are made under the track, all hidden: the
// stopwatches and the beams of the 16 traffic slots and the three blockers.

int Race_GameTypeOvertake::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable == 0)
	{
		return 1;
	}
	Siff::NavData::Navigation::s_pNavigation->DisableRacingLinesUsingMarker("TrackEnablePointOR", 0);
	SeDefinitionNode* const stopwatch = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/stopwatch_entity.mb:se_entity_root_stopwatch.model").Get();
	SeDefinitionNode* const beam = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/trafficattackbeam_entity.mb:se_entity_trafficattackbeam.model").Get();
	if (stopwatch != 0)
	{
		for (int i = 0; i < 16; ++i)
		{
			if (m_endMarkers[i].Get() == 0)
			{
				m_endMarkers[i] = SePtr<SeInstanceTransformNode >(static_cast<SeInstanceTransformNode*>(
					stopwatch->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 1).Get()));
				if (m_endMarkers[i].Get() != 0)
				{
					m_endMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
			if (m_linkMarkers[i].Get() == 0)
			{
				m_linkMarkers[i] = SePtr<SeInstanceTransformNode >(static_cast<SeInstanceTransformNode*>(
					beam->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 1).Get()));
				if (m_linkMarkers[i].Get() != 0)
				{
					m_linkMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
		}
	}
	SeDefinitionNode* const cube = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/primcubewave_entity.mb:se_entity_root_primcubewave.model").Get();
	if (cube != 0)
	{
		for (int i = 0; i < 3; ++i)
		{
			m_blockerMarkers[i] = SePtr<SeInstanceTransformNode >(static_cast<SeInstanceTransformNode*>(
				cube->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 1).Get()));
			if (m_blockerMarkers[i].Get() != 0)
			{
				m_blockerMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
	return 1;
}

void Race_GameTypeOvertake::HideTraffic()
{
	for (unsigned int i = 0; i < 0x80; ++i)
	{
		Traffic* const traffic = m_traffic[i];
		if (traffic->m_active != 0)
		{
			traffic->SetActive(0);
		}
	}
	for (unsigned int i = 0; i < 16; ++i)
	{
		if (m_linkMarkers[i].Get() != 0)
		{
			m_linkMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (m_endMarkers[i].Get() != 0)
		{
			m_endMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		if (m_blockerMarkers[i].Get() != 0)
		{
			m_blockerMarkers[i].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

void Race_GameTypeOvertake::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
	{
		m_gameOverSent = 1;
		HideTraffic();

		// the players that reached the target without a miss get the perfect award
		const int* const crashed = m_crashed;
		for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
		{
			if (crashed[i] == 0)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer != 0)
				{
					if (m_Setup.m_targetScore - racer->m_pRacerStats->m_score <= 0 && racer->m_control != EControlType_AI &&
						racer->m_control != EControlType_RemoteAI)
					{
						racer->HandleScoringMessage(HASH_Score_EndingTrafficattackUntouched, 0, 1);
					}
				}
			}
		}
		break;
	}
	case ::eRaceModeEvent_Eliminated:
	case ::eRaceModeEvent_Finished:
		PlayerEliminated(static_cast<unsigned int>(racerIndex), ::eFinishReason_TimeOver);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}

// OnPostIntegrate: once the race runs (situation 3 or 4, past the last second of the countdown)
// and the mode is not over, the 128 traffic cars update; when no live car of
// the wave before last remains, the next wave spawns. With its markers
//, each live car that follows another shows a link between
// them: its frame turned round about up, at the middle of the two (half a unit up), as an end
// marker for a pair (kind 1), and a ribbon aligned along the link, its length eight times
// the gap (a quarter for kind 2), as the pair's link or one of three blocker links
//. Unused markers hide.
void Race_GameTypeOvertake::OnPostIntegrate(float dt)
{
	if (Siff::NavData::Navigation::s_pNavigation == 0 || static_cast<unsigned int>(RaceHandler::m_eRaceSituation - 3) >= 2)
	{
		return;
	}
	if (RaceHandler::GetCurrentStateID() == StateID_ShowCountdown)
	{
		GameState_ShowCountdown* const countdown = static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent);
		if (countdown != 0 && countdown->GetTotalTimeRemaining() > 1.0f)
		{
			return;
		}
	}
	if (m_gameOverSent != 0)
	{
		return;
	}
	const int wave = m_wave;
	int waiting = 0;
	for (int i = 0; i < 0x80; ++i)
	{
		Traffic* const car = m_traffic[i];
		if (car->m_active != 0)
		{
			if (car->m_wave == wave - 2 && car->m_passedMask == 0)
			{
				waiting = 1;
			}
			m_traffic[i]->Update(dt);
		}
	}
	if (waiting == 0 && WaveSpawn(m_wave) != 0)
	{
		++m_wave;
	}
	if (m_linkMarkers[0].Get() == 0)
	{
		return;
	}
	unsigned int pairs = 0;
	unsigned int blockers = 0;
	for (int i = 0; i < 0x80; ++i)
	{
		const Traffic* const car = m_traffic[i];
		const int kind = car->m_link;
		if (car->m_active == 0 || kind <= 0 || car->m_pLinked == 0)
		{
			continue;
		}
		SlSimdMath::SlMatrix4 frame;
		SlSimdMath::CopyMatrix(frame, car->m_frame);
		SlSimdMath::SlVector4 up;
		up = frame.row[1];
		SlSimdMath::SlMatrix4 turn;
		SlSimdMath::SlMat::Identity().Store(turn);
		SlMatrix4_PreRotateY(&turn, kPi);
		SlSimdMath::Multiply(SlSimdMath::SlMat(turn), frame).Store(frame);
		const SlSimdMath::SlVec ahead = SlSimdMath::SlVec(car->m_pLinked->m_frame.row[3]) + up;
		const SlSimdMath::SlVec middle = (SlSimdMath::SlVec(car->m_frame.row[3]) + up + ahead) * SlSimdMath::SlVec(0.5f, 0.5f, 0.5f, 0.5f);
		middle.Store(frame.row[3]);
		frame.row[3].Y() += 0.5;
		if (m_traffic[i]->m_link == 1 && pairs < 0x10)
		{
			{
				SeInstanceTransformNode* const node = m_endMarkers[pairs].Get();
				node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				SlSimdMath::CopyMatrix(node->m_local, frame);
				node->m_bLocalChanged = 1;
				node->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
				}
			}
		}
		SlSimdMath::SlVector4 along;
		(middle - ahead).Store(along);
		AlignToDir(along, up, g_SlVector4_YAxis, frame);
		const float length = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(along))).X() * 8.0f;
		const SlSimdMath::SlVec thin = SlSimdMath::SlVec(g_SlVector4_XAxis) * 0.1f;
		SlSimdMath::SlVec wide = SlSimdMath::SlVec(g_SlVector4_YAxis);
		SlSimdMath::SlVec deep = SlSimdMath::SlVec(g_SlVector4_ZAxis) * length;
		if (m_traffic[i]->m_link == 2)
		{
			wide = wide * 0.25f;
			deep = deep * 0.25f;
		}
		SlSimdMath::SlMatrix4 ribbon;
		SlSimdMath::Transform(thin, frame).Store(ribbon.row[0]);
		SlSimdMath::Transform(wide, frame).Store(ribbon.row[1]);
		SlSimdMath::Transform(deep, frame).Store(ribbon.row[2]);
		middle.Store(ribbon.row[3]);
		if (m_traffic[i]->m_link == 1)
		{
			if (pairs < 0x10)
			{
				{
					SeInstanceTransformNode* const node = m_linkMarkers[pairs].Get();
					node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
					SlSimdMath::CopyMatrix(node->m_local, ribbon);
					node->m_bLocalChanged = 1;
					node->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
					}
				}
				++pairs;
			}
		}
		else if (blockers < 3)
		{
			{
				SeInstanceTransformNode* const node = m_blockerMarkers[blockers].Get();
				node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				SlSimdMath::CopyMatrix(node->m_local, ribbon);
				node->m_bLocalChanged = 1;
				node->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
				}
			}
			++blockers;
		}
	}
	for (unsigned int k = pairs; k < 0x10; ++k)
	{
		m_linkMarkers[k]->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		m_endMarkers[k]->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	for (unsigned int k = blockers; k < 3; ++k)
	{
		m_blockerMarkers[k]->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void Race_GameTypeOvertake::Reset()
{
	Race_GameTypeBase::Reset();

	m_phantomDefinition->m_widthRadius = m_Setup.m_phantomExtents.m128_f32[0];
	m_phantomDefinition->m_height = m_Setup.m_phantomExtents.m128_f32[1];
	m_phantomDefinition->m_depth = m_Setup.m_phantomExtents.m128_f32[2];
	HideTraffic();
	m_gameOverSent = 0;

	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		m_timeLeft[i] = static_cast<float>(m_Setup.m_timeLimit);
		m_crashed[i] = 0;
		m_crashFlags[i] = 0;
		m_longestTime[i] = static_cast<float>(m_Setup.m_timeLimit);
		m_pickupsUsed[i] = 0;
	}

	m_wave = 0;
	m_trafficTutorialTimer = 20.0f;
	m_introShown = 0;
	m_trafficTutorialPending = 1;
}

// The waves sheet (its name hash from the setup's "Waves" cell). Its "Waves" column lists the
// wave order as "wave(distance)" entries across Col1..Col10; "Time_SS" (split screen, more than
// one local human) or "Time" lists "(a,bonus)" pairs for the same entries. Each "WaveN" column
// (N from 1, up to 32) is one row of wave N's cars: a cell per lane, its first letter the type
// (B blocker, W weaver), an optional capital letter linking partners, then an optional digit. The
// rows are numbered from the back.

void Race_GameTypeOvertake::SetupFromDatabase(ExcelData* data)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const sheet = data->GetWorksheet(static_cast<unsigned int>(m_Setup.m_waves));
	if (sheet == 0)
	{
		return;
	}
	m_numSequence = 0;
	m_numWaveDefs = 0;
	if (m_pWaveDefs != 0)
	{
		delete[] m_pWaveDefs;
		m_pWaveDefs = 0;
	}

	Column* column = sheet->GetColumnByName("Waves");
	if (column != 0)
	{
		char text[0x100] = { 0 };
		char cellName[16];
		for (int i = 1; i <= 10; ++i)
		{
			sprintf_s(cellName, 16, "Col%d", i);
			if (column->GetString(cellName, "") != 0)
			{
				strcat_s(text, 0x100, column->GetString(cellName, ""));
			}
		}
		int count = 0;
		const char* cursor = text;
		WaveSequenceEntry* entry = m_sequence;
		do
		{
			if (*cursor == 0)
			{
				break;
			}
			int wave = 0;
			int distance = 0;
			sscanf_s(cursor, "%d(%d)", &wave, &distance);
			entry->m_wave = wave - 1;
			entry->m_distance = distance;
			cursor = strchr(cursor, ')');
			if (cursor != 0)
			{
				++cursor;
			}
			++count;
			++entry;
		} while (cursor != 0);
		m_numSequence = count;
	}

	column = sheet->GetColumnByName("Time_SS");
	if ((RaceHandler::GetNumLocalHumanRacers() != 1 && column != 0)
		|| (column = sheet->GetColumnByName("Time")) != 0)
	{
		char text[0x100] = { 0 };
		char cellName[16];
		for (int i = 1; i <= 10; ++i)
		{
			sprintf_s(cellName, 16, "Col%d", i);
			if (column->GetString(cellName, "") != 0)
			{
				strcat_s(text, 0x100, column->GetString(cellName, ""));
			}
		}
		const char* cursor = text;
		WaveSequenceEntry* entry = m_sequence;
		do
		{
			if (*cursor == 0)
			{
				break;
			}
			int first = 0;
			int bonus = 0;
			sscanf_s(cursor, "(%d,%d)", &first, &bonus);
			entry->m_targetTime = first;
			entry->m_bonusTime = bonus;
			cursor = strchr(cursor, ')');
			if (cursor != 0)
			{
				++cursor;
			}
			++entry;
		} while (cursor != 0);
	}

	char name[16];
	for (unsigned int i = 1; i <= 0x20; ++i)
	{
		sprintf_s(name, 16, "Wave%d", i);
		if (sheet->GetColumnByName(name) == 0)
		{
			break;
		}
		m_numWaveDefs = i;
	}
	m_pWaveDefs = new OvertakeWaveData[m_numWaveDefs];

	for (int w = 0; w < m_numWaveDefs; ++w)
	{
		OvertakeWaveData& wave = m_pWaveDefs[w];
		int rows = 0;
		wave.m_cars.Clear();
		char waveName[16];
		sprintf_s(waveName, 16, "Wave%d", w + 1);
		for (unsigned int c = 0; c < sheet->m_columnCount; ++c)
		{
			Column* const row = sheet->GetColumnByIndex(c);
			if (_stricmp(row->m_name, waveName) != 0)
			{
				continue;
			}
			for (int lane = 0; lane < 10; ++lane)
			{
				char cellName[16];
				sprintf_s(cellName, 16, "Col%d", lane + 1);
				if (row->GetString(cellName, "") == 0)
				{
					continue;
				}
				int extra = -1;
				int link = 0;
				const char* cell = row->GetString(cellName, "");
				int at = 1;
				const int type = cell[0] == 'B' ? 2 : (cell[0] == 'W');
				cell = row->GetString(cellName, "");
				if (static_cast<unsigned char>(cell[1] - 'A') <= 25)
				{
					link = cell[1];
					at = 2;
				}
				cell = row->GetString(cellName, "");
				if (static_cast<unsigned char>(cell[at] - '0') <= 9)
				{
					extra = cell[at] - '0';
				}
				WaveCar car;
				car.m_row = rows;
				car.m_lane = lane;
				car.m_extra = extra;
				car.m_type = type;
				car.m_link = link;
				wave.m_cars.Add(car);
			}
			++rows;
		}
		for (unsigned int i = 0; i < m_pWaveDefs[w].m_cars.GetSize(); ++i)
		{
			WaveCar& car = m_pWaveDefs[w].m_cars[i];
			car.m_row = rows - 1 - car.m_row;
		}
	}
}

// ~Race_GameTypeOvertake: the traffic cars and the wave table deleted, the phantom definition let go, and every
// marker taken out of the graph and let go (each link marker before its end marker, then the blockers).

Race_GameTypeOvertake::~Race_GameTypeOvertake()
{
	for (int i = 0; i < 128; ++i)
	{
		delete m_traffic[i];
		m_traffic[i] = 0;
	}
	delete[] m_pWaveDefs;
	m_pWaveDefs = 0;
	SeNodeRelease::Release(m_phantomDefinition);
	for (int i = 0; i < 16; ++i)
	{
		if (m_linkMarkers[i].Get() != 0)
		{
			m_linkMarkers[i]->RemoveFromGraph(1);
		}
		SeNodeRelease::Release(m_linkMarkers[i]);
		if (m_endMarkers[i].Get() != 0)
		{
			m_endMarkers[i]->RemoveFromGraph(1);
		}
		SeNodeRelease::Release(m_endMarkers[i]);
	}
	for (int i = 0; i < 3; ++i)
	{
		if (m_blockerMarkers[i].Get() != 0)
		{
			m_blockerMarkers[i]->RemoveFromGraph(1);
		}
		SeNodeRelease::Release(m_blockerMarkers[i]);
	}
}

// SetupLoadInit reads the tuning sheet (the front end's, else "Overtake_1_Tuning"; a world tour
// event's sheet wins over both) for the selected difficulty, then the waves spreadsheet
// (SetupFromDatabase), and resets the mode.

void Race_GameTypeOvertake::SetupLoadInit()
{
	ExcelData excel;
	const char* const setup = SetupSpreadsheetOT;
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "Overtake_1_Tuning";
	}
	const char* const waves = WavesSpreadsheetOT;
	void* data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(setup));
	if (data != 0)
	{
		excel.InitHashes();
		excel.m_base = static_cast<ExcelDataHeader*>(data);
		excel.FixupData();
		const unsigned int difficulty = g_GameConfig.m_difficulty;
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
		PopulateSetup(&excel, sheet, difficulty);
	}
	data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(waves));
	if (data != 0)
	{
		excel.InitHashes();
		excel.m_base = static_cast<ExcelDataHeader*>(data);
		excel.FixupData();
		SetupFromDatabase(&excel);
	}
	Reset();
}
