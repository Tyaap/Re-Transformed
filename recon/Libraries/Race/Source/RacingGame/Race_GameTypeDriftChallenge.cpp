#include "CameraManager.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Inventory.h"
#include "RaceHandler.h"
#include "Race_GameTypeDriftChallenge.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SmsMsgParam.h"
#include <math.h>
#include "GameStringHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include <stdlib.h>
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/Race_GameTypeBoostChallenge.h"
#include <new>
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameDatabase.h"
#include <string.h>
#include "Libraries/Race/Source/StatusEffect.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Track.h"
#include "Libraries/Race/Source/EntityVisibilityManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "RacerMarkerService.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"

#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "GameCamera.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeRender/Common/SeDecal.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The saved tuning values of this file's setup classes (the XML names are the original strings).

static unsigned int EnableCollision = 1;              // 0x00B89FA8
static float BackMarkerSpeedAffect = 1.1f;                  // 0x00B89FAC  BackMarkerSpeedAffect
static float LeaderSpeedAffect = 0.9f;                  // 0x00B89FB0  LeaderSpeedAffect
float g_Race_GameTypeDriftChallenge_timeLimit = 180.0f;               // 0x00B89F90  time_limit
static int ZoneTargetCount = 10;                   // 0x00B89F94  target_score + 1
float g_Race_GameTypeDriftChallenge_zoneWidthLand = 10.0f;            // 0x00B89F98  zone_width_land
float g_Race_GameTypeDriftChallenge_zoneWidthWater = 10.0f;           // 0x00B89F9C  zone_width_water
float g_Race_GameTypeDriftChallenge_zoneTimeStepSize = 10.0f;         // 0x00B89FA0  ZonetimeStepSize
float g_Race_GameTypeDriftChallenge_zoneTimePerStep = 1.0f;           // 0x00B89FA4  ZonetimePerStep

// The drift challenge's racers and zones. Members: the game is over, the number of zones, the zones (0x90 bytes each: passed, the viewports it is coloured for, its node, its three graph nodes, a flag for whether it is on water), each racer's passed gates (0x100 words, 0x400 bytes per racer), each racer's particle effect (0xE0 bytes), a flag for whether the game nodes are on, a 0x60-byte record per racer (score, time left, the time left last frame, the current zone or -1, the zone gates, the time in the zone, eliminated and when, finished and when, the last lap, a flag for whether the counters are shown), the leader's lap (at most 3), a HUD flag and a flag for the challenge having succeeded.
// Not verified against the running game. The functions are named from the matched symbol list (same names and order or callees). The k* names are descriptive.

unsigned char g_Race_GameTypeDriftChallenge_driftScoreActive[56];            // 0x00C4B100  driftScoreActive, per viewport

namespace
{
	const unsigned int kNumZones = 0x100;
	const unsigned int kNumGates = 0x100;
	const unsigned int kNumRacerSlots = 12;

	const unsigned int kNumLeaderLaps = 4;

	// the race mode events (8: the gate passed as failed and the zone failed). Guessed: the names.
	enum eDriftEvent
	{
		kEvent_PassGate = 4,
		kEvent_FailGate = 8
	};

	const float kTimerScale = 100.0f;                   // 0x00A33F70
	const float kWarningTime = 11.0f;                   // 0x00A109AC
	const float kFinalWarningTime = 6.0f;               // 0x00AB42E0
	const float kCountersDelay = 10.0f;                 // 0x009CDF34

	const float kCheckpointBurstTime = 2.0f;
	const float kParTimeShare = 0.9f;

	const unsigned int kGhostCollisionTypes = CollisionTypes_Racer | CollisionTypes_Weapon;

	const unsigned int kSeed = 0x4D2;

	const int kEvent_Finish = static_cast<int>(HASH_TargetSmash);

	struct DriftSortRecord
	{
		int a;
		float b;
		int c;
		float d;
		float score;
		int racer;
		float distance;
	};
}

static const char* DriftChallenge_FolderName = "DriftChallenge_InstanceData"; // 0x00B89FB4 ("DriftChallenge_InstanceData")

static const char* SetupSpreadsheet = "GameData\\DriftChallenge_Tuning.dat";                             // 0x00B89FC8  "GameData\\DriftChallenge_Tuning.dat"

void Race_GameTypeDriftChallenge::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "BackMarkerSpeedAffect", &BackMarkerSpeedAffect, flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessF32(parent, "LeaderSpeedAffect", &LeaderSpeedAffect, flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessBool(parent, "EnableCollision", &EnableCollision, flags);
	}
}

void Race_GameTypeDriftChallenge::PopulateSetup(ExcelData* data, const char* sheet, unsigned int index)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const worksheet = data->GetWorksheet(sheet);
	if (worksheet == 0)
	{
		return;
	}
	Column* const column = worksheet->GetColumnByIndex(index);
	if (column == 0)
	{
		return;
	}
	g_Race_GameTypeDriftChallenge_timeLimit = column->GetFloat("time_limit", 0.0f);
	ZoneTargetCount = column->GetInt("target_score", 0) + 1;
	g_Race_GameTypeDriftChallenge_zoneWidthLand = column->GetFloat("zone_width_land", 0.0f);
	g_Race_GameTypeDriftChallenge_zoneWidthWater = column->GetFloat("zone_width_water", 0.0f);
	g_Race_GameTypeDriftChallenge_zoneTimeStepSize = column->GetFloat("ZonetimeStepSize", 0.0f);
	g_Race_GameTypeDriftChallenge_zoneTimePerStep = column->GetFloat("ZonetimePerStep", 0.0f);
}

void Race_GameTypeDriftChallenge::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	if (flags != 0)
	{
		SerialiseModeXmlSheet(SlXML::AccessAttribute(parent, "DriftChallenge", flags, 1), flags);
	}
}

unsigned int Race_GameTypeDriftChallenge::Succeeded(int racer)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racer == -1)
	{
		return m_succeeded;
	}
	const Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0)
	{
		return 0;
	}
	return (car->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0;
}

void Race_GameTypeDriftChallenge::UpdateCurrentPositions(RacePosition* positions)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	DriftSortRecord records[12];
	for (int i = 0; i < count; ++i)
	{
		const DriftChallengeRacer& entry = m_racers[i];
		const int score = entry.m_score;
		const float distance = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
		records[i].racer = i;
		records[i].score = static_cast<float>(score);
		records[i].a = entry.m_eliminated;
		records[i].c = entry.m_finished;
		records[i].b = entry.m_eliminatedTime;
		records[i].d = entry.m_finishedTime;
		records[i].distance = distance;
	}
	qsort(records, static_cast<size_t>(count), sizeof(DriftSortRecord), ChallengePositionCompare);
	for (int i = 0; i < count; ++i)
	{
		positions[i].m_racer = records[i].racer;
		positions[i].m_key = 100.0f - static_cast<float>(i);
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

int Race_GameTypeDriftChallenge::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesOn = 1;
	}
	return 1;
}

void Race_GameTypeDriftChallenge::ShowGateCounter(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0 && car->m_view != Racer::kNoView && !car->IsUnderAiControl())
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, car->m_view, 0, 0);
	}
}

// the gates still to pass (and the counter's text)
void Race_GameTypeDriftChallenge::UpdateGateCounter(unsigned int racer)
{
	static const unsigned int gateHash = Hash("GATES_LEFT_AMOUNT");
	const DriftChallengeRacer* const record = &m_racers[racer];
	if (record->m_countersShown == 0)
	{
		return;
	}
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	HUD::MsgParam gatesLeft(ZoneTargetCount - record->m_score);
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, car->m_view,
		&gatesLeft, 1);
	HUD::MsgParam text(static_cast<int>(gateHash));
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, car->m_view,
		&text, 1);
}

void Race_GameTypeDriftChallenge::ShowTimer(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0 && car->m_view != Racer::kNoView && !car->IsUnderAiControl())
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, car->m_view, 0, 0);
	}
}

// the counters appear once the racer is under way (or after ten seconds); the time left runs
// down; with one viewport the last ten and the last five seconds are announced each second
void Race_GameTypeDriftChallenge::UpdateTimer(unsigned int racer)
{
	if (m_racers[racer].m_countersShown == 0)
	{
		const RacerStats* const stats = RaceHandler::GetCar(static_cast<int>(racer))->m_pRacerStats;
		if (stats != 0 && (stats->m_checkpoint == 0 || RaceHandler::m_RaceTime.m_fTime > kCountersDelay))
		{
			m_racers[racer].m_countersShown = 1;
			ShowGateCounter(racer);
			ShowTimer(racer);
		}
	}
	if (m_racers[racer].m_countersShown != 0)
	{
		m_racers[racer].m_timeLeft -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
		if (car != 0 && car->m_view != Racer::kNoView && !car->IsUnderAiControl())
		{
			const HUD::MsgParam params[4] = { HUD::MsgParam(m_racers[racer].m_timeLeft), HUD::MsgParam(kTimerScale), HUD::MsgParam(0), HUD::MsgParam(HUD::TimerFormat_Floor) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, car->m_view,
				params, 4);
		}
	}
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != 1)
	{
		return;
	}
	// the first racer's clock (the only one with a single viewport)
	const float now = m_racers[0].m_timeLeft;
	const float before = m_racers[0].m_lastTimeLeft;
	m_racers[0].m_lastTimeLeft = now;
	unsigned char warning;              // 3 final, 2 first
	if (!(!(now <= kFinalWarningTime)))
	{
		warning = 3;
	}
	else if (!(!(now <= kWarningTime)))
	{
		warning = 2;
	}
	else
	{
		return;
	}
	if (static_cast<float>(floor(now)) != static_cast<float>(floor(before)))
	{
		if (warning == 2)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT, 0, 0, 0);
		}
		else if (warning == 3)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT_FINAL, 0, 0, 0);
		}
	}
}

void Race_GameTypeDriftChallenge::ShowDriftScore(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	unsigned char& active = g_Race_GameTypeDriftChallenge_driftScoreActive[car->m_view];
	if (active == 0)
	{
		active = 1;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_SHOW, car->m_view, 0, 0);
	}
}

void Race_GameTypeDriftChallenge::FinishDriftScore(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	unsigned char& active = g_Race_GameTypeDriftChallenge_driftScoreActive[car->m_view];
	if (active != 0)
	{
		active = 0;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_ANIM_OFF, car->m_view, 0, 0);
	}
}

void Race_GameTypeDriftChallenge::UpdateDriftScore(unsigned int racer, float bonus)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	const HUD::MsgParam params[2] = { HUD::MsgParam(bonus), HUD::MsgParam(m_racers[racer].m_zoneGates) };
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_SET, car->m_view,
		params, 2);
}

// the leader drifts a little less well (x0.9) and the last racer still in a little better (x1.1)
float Race_GameTypeDriftChallenge::GetVehicleClassMul(Racer* racer, float value)
{
	float result = value;
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	if (numRacers > 0)
	{
		const int position = RaceHandler::GetCurrentPosition(racer->m_index);
		int last = -1;
		for (int place = RaceHandler::m_iNumActiveRacers - 1; place >= 0; --place)
		{
			const int candidate = RaceHandler::m_pRacePositions[place].m_racer;
			if (m_racers[static_cast<unsigned int>(candidate)].m_eliminated == 0)
			{
				last = candidate;
				break;
			}
		}
		if (position == 0)
		{
			result = LeaderSpeedAffect * value;
		}
		if (last == racer->m_index)
		{
			result = BackMarkerSpeedAffect * result;
		}
	}
	return result;
}

// a racer starting a new lap gets a gift boost; a new leader lap (up to 3) clears the zones
void Race_GameTypeDriftChallenge::UpdateLaps()
{
	const unsigned int numRacers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		unsigned int& lastLap = m_racers[i].m_lastLap;
		const unsigned int lap = static_cast<unsigned int>(RaceHandler::GetCar(static_cast<int>(i))->m_pRacerStats->m_currentLap);
		if (lastLap < lap)
		{
			Inventory* const inventory = static_cast<Inventory*>(
				RaceHandler::GetCar(static_cast<int>(i))->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0)
			{
				inventory->AddWeapon(::kWPN_BOOST, 0, 0, 0, 0);
			}
		}
		lastLap = lap;
	}
	unsigned int leaderLap = static_cast<unsigned int>(GetLeaderCurrentLap());
	if (leaderLap >= kNumLeaderLaps)
	{
		leaderLap = kNumLeaderLaps - 1;
	}
	if (m_leaderLap < leaderLap)
	{
		m_leaderLap = leaderLap;
		for (unsigned int zone = 0; zone < m_numGates; ++zone)
		{
			m_zones[zone].m_passedMask = 0;
		}
	}
}
void Race_GameTypeDriftChallenge::SendFinishPlayerMessage(unsigned int racer)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	if (m_racers[racer].m_finished == 0)
	{
		m_racers[racer].m_finished = 1;
		m_racers[racer].m_finishedTime = RaceHandler::m_RaceTime.m_fTime;
		SendNetMessage_RaceModeEvent(static_cast<int>(racer), ::eRaceModeEvent_Finished, 0, 0);
	}
}

// a racer that passed every gate scores and gets the "Drift More" sticker
void Race_GameTypeDriftChallenge::RacerFinished(unsigned int racer)
{
	m_racers[racer].m_finished = 1;
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	const int* const gates = m_passedGates[racer];
	for (unsigned int i = 0; i < kNumGates; ++i)
	{
		if (gates[i] == 0)
		{
			return;
		}
	}
	car->HandleScoringMessage(static_cast<int>(HASH_Score_EndingDiftchallengePerfectdrift), 0, 1);
	::User* const user = car->m_pUser;
	if (user != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, "Drift More", 1, 0);
	}
}

// the time bonus of the zone the racer is in: whole steps of time spent in it
float Race_GameTypeDriftChallenge::GetTimeBonus(unsigned int racer)
{
	float bonus = 0.0f;
	if (m_racers[racer].m_zone >= 0)
	{
		const float steps = static_cast<float>(floor(m_racers[racer].m_zoneTime / g_Race_GameTypeDriftChallenge_zoneTimeStepSize));
		bonus = steps * g_Race_GameTypeDriftChallenge_zoneTimePerStep;
	}
	return bonus;
}

void Race_GameTypeDriftChallenge::HideDriftScore(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	unsigned char& active = g_Race_GameTypeDriftChallenge_driftScoreActive[car->m_view];
	if (active != 0)
	{
		active = 0;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_HIDE, car->m_view, 0, 0);
	}
}

void Race_GameTypeDriftChallenge::HideGateCounter(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_HIDE, car->m_view, 0, 0);
}

void Race_GameTypeDriftChallenge::HideTimer(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
	{
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, car->m_view, 0, 0);
}

// every racer's drift score, gate counter and timer go and its effect stops; the game is over
void Race_GameTypeDriftChallenge::Completed(int)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		HideDriftScore(i);
		HideGateCounter(i);
		HideTimer(i);
		GameEffect* const effect = &m_effects[i];
		effect->Stop();
	}
	m_gameOverSent = 1;
}

float Race_GameTypeDriftChallenge::GetSplineWidthAtDistance(float along, float near, float far)
{
	if (along < 0.0f)
	{
		along = 0.0f;
	}
	else if (along > 1.0f)
	{
		along = 1.0f;
	}
	const float rest = 1.0f - along;
	const float offset = (far - near) * rest;
	return near + offset;
}

// A transform at "to", looking from "from" towards it with Y up.
void DriftChallenge_LookAtMatrix(SlSimdMath::SlMatrix4& matrix, const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to)
{
	using namespace SlSimdMath;
	SlVec(cYAxis).Store(matrix.row[1]);
	SlVec(cXAxis).Store(matrix.row[0]);
	SlVec(cZAxis).Store(matrix.row[2]);
	SlVec(cWAxis).Store(matrix.row[3]);
	const SlVec forward = SlVec(to) - SlVec(from);
	const SlVec right = Cross3(forward, SlVec(cYAxis));
	const SlVec up = Cross3(right, forward);
	Normalise3(up).Store(matrix.row[1]);
	Normalise3(right).Store(matrix.row[0]);
	Normalise3(forward).Store(matrix.row[2]);
	matrix.row[3] = to;
	matrix.row[3].W() = 1.0f;
}

float Race_GameTypeDriftChallenge::GetZoneWidth(unsigned int zone)
{
	if (m_zones[zone].m_onWater != 0)
	{
		return g_Race_GameTypeDriftChallenge_zoneWidthWater * 0.5f;
	}
	return g_Race_GameTypeDriftChallenge_zoneWidthLand * 0.5f;
}

float Race_GameTypeDriftChallenge::GetZoneWidthMax(unsigned int zone)
{
	if (m_zones[zone].m_onWater != 0)
	{
		return g_Race_GameTypeDriftChallenge_zoneWidthWater * 0.5f;
	}
	return g_Race_GameTypeDriftChallenge_zoneWidthLand * 0.5f;
}

// marks the zone as coloured for the racer's viewport
void Race_GameTypeDriftChallenge::SetColourZone(unsigned int zone, unsigned int racer)
{
	if (m_zones[zone].m_entity == 0)
	{
		return;
	}
	const unsigned int viewport = RaceHandler::GetCar(static_cast<int>(racer))->m_view;
	if (viewport != 0xFFFFFFFF)
	{
		m_zones[zone].m_colourMask |= 1u << viewport;
	}
}

void Race_GameTypeDriftChallenge::ResetScores()
{
	const float limit = g_Race_GameTypeDriftChallenge_timeLimit;
	for (unsigned int i = 0; i < kNumRacerSlots; ++i)
	{
		m_racers[i].m_score = 0;
		m_racers[i].m_timeLeft = limit;
		m_racers[i].m_zoneGates = -1;
		m_racers[i].m_zone = -1;
		m_racers[i].m_gateTime2 = 0.0f;
		SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_racers[i].m_vector);
		m_racers[i].m_gateTime = 0.0f;
		m_racers[i].m_eliminated = 0;
		m_racers[i].m_zoneTime = 0.0f;
		m_racers[i].m_finished = 0;
		m_racers[i].m_eliminatedTime = 0.0f;
		m_racers[i].m_lastLap = 0;
		m_racers[i].m_finishedTime = 0.0f;
		m_racers[i].m_countersShown = 0;
	}
}

// a racer's score, or (for -1) the best score of the local players
int Race_GameTypeDriftChallenge::GetWTCriteria(int racer)
{
	if (racer != -1)
	{
		return m_racers[static_cast<unsigned int>(racer)].m_score;
	}
	int best = m_racers[0].m_score;
	for (int i = 1; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		const int score = m_racers[static_cast<unsigned int>(i)].m_score;
		if (best <= score)
		{
			best = score;
		}
	}
	return best;
}

void Race_GameTypeDriftChallenge::UpdateHud()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(i);
		if (car == 0 || car->m_view == Racer::kNoView || car->IsUnderAiControl())
		{
			continue;
		}
		const unsigned int racer = static_cast<unsigned int>(i);
		UpdateGateCounter(racer);
		UpdateTimer(racer);
		if (m_racers[racer].m_zone >= 0)
		{
			UpdateDriftScore(racer, GetTimeBonus(racer));
		}
	}
	m_hudFlag = 0;
}

// a racer that is not already out is eliminated (and the time noted)
void Race_GameTypeDriftChallenge::SendEliminatePlayerMessage(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0 && (car->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0)
	{
		return;
	}
	PlayerEliminated(racer, ::eFinishReason_TimeOver);
	if (m_racers[racer].m_eliminated == 0)
	{
		m_racers[racer].m_eliminated = 1;
		m_racers[racer].m_eliminatedTime = RaceHandler::m_RaceTime.m_fTime;
	}
}

// Failing a zone gate: the racer's zone progress is cleared (zone and gates -1, times 0) and
// every zone record with that gate id (the record's word 0x5C before its passed flag) is
// switched off (the drift score display goes too, message 0x5E, for a human racer whose view
// showed it) and its graph nodes lose the render masks of the racers on the racer's view.
void Race_GameTypeDriftChallenge::FailZoneGate(unsigned int racer, int gate)
{
	m_racers[racer].m_gateTime = 0.0f;
	m_racers[racer].m_gateTime2 = 0.0f;
	m_racers[racer].m_zone = -1;
	m_racers[racer].m_zoneGates = -1;
	unsigned int viewport = 0xFFFFFFFF;
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0)
	{
		viewport = car->m_view;
	}
	for (unsigned int zone = 0; zone < m_numGates; ++zone)
	{
		if (m_zones[zone].m_gateId != gate)
		{
			continue;
		}
		const Racer* const owner = RaceHandler::GetCar(static_cast<int>(racer));
		if (owner != 0 && owner->m_view != Racer::kNoView && owner->m_control != EControlType_AI &&
			owner->m_control != EControlType_RemoteAI
			&& g_Race_GameTypeDriftChallenge_driftScoreActive[owner->m_view] != 0)
		{
			g_Race_GameTypeDriftChallenge_driftScoreActive[owner->m_view] = 0;
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DRIFT_SCORE_HIDE, owner->m_view, 0, 0);
		}
		m_zones[zone].m_active = 0;
		if (viewport == 0xFFFFFFFF)
		{
			continue;
		}
		SeGraphNode* const graphC = m_zones[zone].m_graphC;
		SeGraphNode* const graphA = m_zones[zone].m_graphA;
		unsigned int mask = 0;
		if (RaceHandler::m_iNumActiveRacers != 0)
		{
			for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
			{
				const Racer* const other = RaceHandler::GetCar(static_cast<int>(i));
				if (other != 0 && (other)->m_renderMask != 0
					&& ((1u << (viewport & 0x1F)) & (1u << other->m_view)) != 0)
				{
					mask |= (other)->m_renderMask;
				}
			}
			if (mask != 0)
			{
				if (m_zones[zone].m_graphB != 0)
				{
					m_zones[zone].m_graphB->ModifyRenderMask(0, mask, 1);
				}
				if (graphC != 0)
				{
					graphC->ModifyRenderMask(0, mask, 1);
				}
				if (graphA != 0)
				{
					graphA->ModifyRenderMask(0, mask, 1);
				}
			}
		}
	}
}

void* Race_GameTypeDriftChallenge::PassZoneGate(unsigned int racer, int gate, bool scored)
{
	unsigned int zone = 0;
	for (; zone < m_numGates; ++zone)
	{
		if (m_zones[zone].m_gateId != gate)
		{
			continue;
		}
		const unsigned int bit = 1u << racer;
		if ((m_zones[zone].m_passedMask & bit) != 0 || m_zones[zone].m_gate == 0)
		{
			return reinterpret_cast<void*>(zone);
		}
		Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
		if (scored)
		{
			const GenHashTable_AnimationHashes reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
			RaceHandler::GetCar(static_cast<int>(racer))->RequestRacerReaction(reaction, 0.0f, 1);
			const float bonus = GetTimeBonus(racer);
			if (bonus > 0.0f)
			{
				SMS::MsgParam shown(bonus);
				car->HandleScoringMessage(HASH_Score_DriftchallengeTimeBonus3, &shown, 1);
			}
			m_racers[racer].m_timeLeft = bonus + m_racers[racer].m_timeLeft;
			FinishDriftScore(racer);
			Announcer::PlayAnnouncerShout(HASH_Race_Checkpoint, 1, 0, 2000);
			SeInstanceNode* const parent = car->GetEntity(::eVehicleType_Current);
			GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
			effect->OnInstance(parent, "SeDefinitionParticleSystem_CHECKPOINT_01", 0, 1);
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(static_cast<GameEffect*>(effect));
			effect->Start(0.0f);
			effect->m_timeLeft = kCheckpointBurstTime;
			effect->m_spawnTimeEnd = kCheckpointBurstTime;
			if (m_racers[racer].m_zoneTime <= m_zones[zone].m_splineLength * kParTimeShare)
			{
				m_passedGates[racer][zone] = 0;
			}
		}
		DriftChallengeRacer* const record = &m_racers[racer];
		record->m_score = record->m_score + 1;
		m_zones[zone].m_passedMask |= bit;
		m_zones[zone].m_active = 0;
		return record;
	}
	return reinterpret_cast<void*>(zone);
}

// SetGhostMode: the boost challenge's (the same as Race_GameTypeBoostChallenge::SetGhostMode).
// A ghost racer's three bodies stop colliding with racers (collision types 0x10 and 0x80) and its vehicle is
// drawn half transparent.
// 0x007A8800 folded into Race_GameTypeBoostChallenge::SetGhostMode on PC (identical code)
void Race_GameTypeDriftChallenge::SetGhostMode(unsigned int ghost)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < static_cast<unsigned int>(count); ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		unsigned int flags = racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
		if (ghost == 0)
		{
			flags |= kGhostCollisionTypes;
		}
		else
		{
			flags &= ~kGhostCollisionTypes;
		}
		racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		flags = racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
		if (ghost == 0)
		{
			flags |= kGhostCollisionTypes;
		}
		else
		{
			flags &= ~kGhostCollisionTypes;
		}
		racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		flags = racer->m_models[::eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
		if (ghost == 0)
		{
			flags |= kGhostCollisionTypes;
		}
		else
		{
			flags &= ~kGhostCollisionTypes;
		}
		racer->m_models[::eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		SeInstanceTransformNode* const entity = racer->GetEntity(::eVehicleType_Current);
		if (ghost == 0)
		{
			SePtr<SeGraphNode> node(entity);
			const SlColourfRGBA colour(1.0f, 1.0f, 1.0f, 1.0f);
			SeInstanceEntityNode::SetColourMul(node, colour, 1, 1);
		}
		else
		{
			SePtr<SeGraphNode> node(entity);
			const SlColourfRGBA colour(1.0f, 1.0f, 1.0f, 0.5f);
			SeInstanceEntityNode::SetColourMul(node, colour, 1, 1);
		}
	}
}

void Race_GameTypeDriftChallenge::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case kEvent_FailGate:
		PassZoneGate(static_cast<unsigned int>(racer), value, false);
		FailZoneGate(static_cast<unsigned int>(racer), value);
		break;
	case ::eRaceModeEvent_GameWon:
		if (value != 0)
		{
			m_succeeded = 1;
		}
		Completed(racer);
		break;
	case kEvent_PassGate:
		PassZoneGate(static_cast<unsigned int>(racer), value, true);
		break;
	case ::eRaceModeEvent_Eliminated:
	{
		if (m_racers[static_cast<unsigned int>(racer)].m_eliminated == 0)
		{
			m_racers[static_cast<unsigned int>(racer)].m_eliminated = 1;
			m_racers[static_cast<unsigned int>(racer)].m_eliminatedTime = RaceHandler::m_RaceTime.m_fTime;
		}
		break;
	}
	case ::eRaceModeEvent_Finished:
		RacerFinished(static_cast<unsigned int>(racer));
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void Race_GameTypeDriftChallenge::UpdateGameOverCheck()
{
	const int count = RaceHandler::m_iNumActiveRacers;
	bool over = true;
	for (int i = 0; i < count; ++i)
	{
		const DriftChallengeRacer* const record = &m_racers[i];
		if (RaceHandler::m_ppCar == 0 || i >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[i] == 0)
		{
			continue;
		}
		const int control = RaceHandler::m_ppCar[i]->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || record->m_finished != 0 || record->m_eliminated != 0)
		{
			continue;
		}
		if (record->m_timeLeft >= 0.0f)
		{
			over = false;
		}
		else
		{
			SendEliminatePlayerMessage(static_cast<unsigned int>(i));
		}
	}
	if (!over)
	{
		return;
	}
	int someoneIn = 0;
	for (int i = 0; i < count; ++i)
	{
		if (m_racers[i].m_eliminated == 0)
		{
			someoneIn = 1;
		}
	}
	if (static_cast<unsigned char>(m_gameOverSent) == 0)
	{
		Race_GameTypeBase::SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, someoneIn, 0);
	}
}

// the game state both Init and Reset clear
void Race_GameTypeDriftChallenge::ResetState()
{
	m_unknownD06C = 0.0f;
	m_nodesOn = 0;
	m_gameOverSent = 0;
	m_weaponsGiven = 0;
	m_succeeded = 0;
	m_resetRacers = 1;
	m_leaderLap = 0;
	m_hudFlag = 1;
	m_unknownD068 = -1;
	m_random.Seed(kSeed);
}

// Every gate's nodes leave the graph, then their references are dropped.
void Race_GameTypeDriftChallenge::ReleaseSceneNodes()
{
	for (unsigned int i = 0; i < m_numGates; ++i)
	{
		DriftChallengeZone& zone = m_zones[i];
		if (zone.m_missedGate.Get() != 0)
		{
			zone.m_missedGate.Get()->RemoveFromGraph(1);
		}
		if (zone.m_gate.Get() != 0)
		{
			zone.m_gate.Get()->RemoveFromGraph(1);
		}
		if (zone.m_graphA.Get() != 0)
		{
			zone.m_graphA.Get()->RemoveFromGraph(1);
		}
		if (zone.m_entity.Get() != 0)
		{
			zone.m_entity.Get()->RemoveFromGraph(1);
		}
		if (zone.m_graphB.Get() != 0)
		{
			zone.m_graphB.Get()->RemoveFromGraph(1);
		}
		if (zone.m_graphC.Get() != 0)
		{
			zone.m_graphC.Get()->RemoveFromGraph(1);
		}
		zone.m_gate = static_cast<TriggerPhantomInstanceNode*>(0);
		zone.m_missedGate = static_cast<TriggerPhantomInstanceNode*>(0);
		zone.m_graphA = static_cast<SeGraphNode*>(0);
		zone.m_entity = static_cast<SeInstanceEntityNode*>(0);
		zone.m_graphB = static_cast<SeGraphNode*>(0);
		zone.m_graphC = static_cast<SeGraphNode*>(0);
	}
}

// StartSetupLoad queues the tuning file ("GameData\DriftChallenge_Tuning.dat") for reloading.
void Race_GameTypeDriftChallenge::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
}

void Race_GameTypeDriftChallenge::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data == 0)
	{
		return;
	}
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "DriftChallenge_1_Tuning";
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
	}
	const unsigned int difficulty = static_cast<unsigned int>(GetWtEventDiff());
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	PopulateSetup(&excel, sheet, difficulty);
	m_unknownD06C = 0.0f;
	m_nodesOn = 0;
	m_gameOverSent = 0;
	m_weaponsGiven = 0;
	m_succeeded = 0;
	m_resetRacers = 1;
	m_leaderLap = 0;
	m_hudFlag = 1;
	m_unknownD068 = -1;
	m_random.Seed(1234);
}

void Race_GameTypeDriftChallenge::Init()
{
	m_weaponsGiven = 0;
	m_trackSetUp = 0;
	m_numGates = 0;
	ResetState();
}

void Race_GameTypeDriftChallenge::Reset()
{
	Race_GameTypeBase::Reset();
	ResetState();
}

// every zone: the racers' render masks are taken off its three graph nodes and its node is
// switched off (ShowZone inlined)
void Race_GameTypeDriftChallenge::HideZones()
{
	for (unsigned int zone = 0; zone < kNumZones; ++zone)
	{
		DriftChallengeZone* const record = &m_zones[zone];
		SeGraphNode* const graphA = record->m_graphA;
		SeGraphNode* const graphB = record->m_graphB;
		SeGraphNode* const graphC = record->m_graphC;
		unsigned int mask = 0;
		for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
		{
			const Racer* const car = RaceHandler::GetCar(static_cast<int>(i));
			if (car != 0 && (car)->m_renderMask != 0 && (1u << car->m_view) != 0)
			{
				mask |= (car)->m_renderMask;
			}
		}
		if (mask != 0)
		{
			if (graphB != 0)
			{
				graphB->ModifyRenderMask(0, mask, 1);
			}
			if (graphC != 0)
			{
				graphC->ModifyRenderMask(0, mask, 1);
			}
			if (graphA != 0)
			{
				graphA->ModifyRenderMask(0, mask, 1);
			}
		}
		SeInstanceEntityNode* const node = record->m_entity;
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
	}
}

// a zone record: no gate id, not active, on land, no par time, nobody passed; its node pointers
// start empty (and are released by the destructor, last to first)
DriftChallengeZone::DriftChallengeZone()
{
	m_gateId = 0;
	m_active = 0;
	m_onWater = 0;
	m_gate = 0;
	m_splineLength = 0.0f;
	m_passedMask = 0;
}

DriftChallengeZone::~DriftChallengeZone()
{
}

void Race_GameTypeDriftChallenge::DoModeTutorial()
{
	ShowModeInitialTutorial(TUTORIAL_DRIFT_CHALLENGE_101);
}

// The colour of a drift zone's entity (each of the 256 zones, 0x90 bytes apart): green when the racer's bit is
// set in the zone's mask, else red; 0 when no zone holds it.
int Race_GameTypeDriftChallenge::GetEntityColour(SlColourf<0, 1, 2, 3>& colour, SePtr<SeInstanceEntityNode> entity, unsigned int racer)
{
	unsigned int zone = 0;
	while (m_zones[zone].m_entity.Get() != SePtr<SeInstanceEntityNode >(entity).Get())
	{
		++zone;
		if (zone >= 0x100)
		{
			return 0;
		}
	}
	if ((m_zones[zone].m_colourMask & (1u << racer)) == 0)
	{
		colour[0] = 10.0f;
		colour[1] = 0.0f;
	}
	else
	{
		colour[0] = 0.0f;
		colour[1] = 10.0f;
	}
	colour[2] = 0.0f;
	colour[3] = 1.0f;
	return 1;
}

// RaceEventInterface: event 0xC17A3014 finishes the racer (SendFinishPlayerMessage); event
// 0x5D82D012 (a gate phantom hit; the host decides in a network game) is sent on as mode event 4
// with the phantom's gate id, or, for a phantom without one whose parent is itself a
// trigger phantom, as mode event 8 with the parent's id.
void Race_GameTypeDriftChallenge::RaceEventInterface(int racer, int event, int, void* data)
{
	if (RaceHandler::m_ppCar == 0 || racer < 0 || racer >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[racer] == 0)
	{
		return;
	}
	if (event != kEvent_Finish)
	{
		if (event != HASH_CollectAnObject)
		{
			return;
		}
		if (Network_IsNetworkGame() && !Network_AmIHost())
		{
			return;
		}
		if (data == 0)
		{
			return;
		}
		TriggerPhantomInstanceNode* const phantom = static_cast<TriggerPhantomInstanceNode*>(data);
		const int gate = static_cast<int>(phantom->m_linkUids[0]);
		if (gate == 0)
		{
			const SePtr<SeNodeBase> parent(phantom->GetParent().Get());
			SeNodeBase* const node = parent.Get();
			if (node != 0 && node->IsA(TriggerPhantomInstanceNode::m_SE_RTTI))
			{
				Race_GameTypeBase::SendNetMessage_RaceModeEvent(racer, kEvent_FailGate, static_cast<int>(static_cast<TriggerPhantomInstanceNode*>(node)->m_linkUids[0]), 0);
				return;
			}
		}
		Race_GameTypeBase::SendNetMessage_RaceModeEvent(racer, kEvent_PassGate, gate, 0);
	}
	else
	{
		SendFinishPlayerMessage(static_cast<unsigned int>(racer));
	}
}

// The zone's length from the spline with the id; false when there is no such node.
bool Race_GameTypeDriftChallenge::CreateSplineFromDataBase(unsigned int zone, const char*, const char*, char*, unsigned int id)
{
	bool found = false;
	const SePtr<SeInstanceSplineNode> spline = SeApp::ms_pSingleton->FindNodeByUid(id, 1, 1);
	if (spline.Get() != 0)
	{
		m_zones[zone].m_onWater = 0;
		m_zones[zone].m_splineLength = spline->GetSplineLength();
		found = true;
	}
	return found;
}

// How far the racer is from the zone's spline, walked in a hundred straight pieces: each piece's line (out to twice
// its length either way) gives a nearest point; the nearest of them is remembered, how far along the spline goes to
// the caller. Far away (and along 0) without a spline.
float Race_GameTypeDriftChallenge::GetDistanceFromSpline(unsigned int racerIndex, unsigned int zone, float& along)
{
	using namespace SlSimdMath;
	const Racer* const racer =
		(RaceHandler::m_ppCar != 0 && static_cast<int>(racerIndex) >= 0 && static_cast<int>(racerIndex) < RaceHandler::m_iNumCarsInRace)
		? RaceHandler::m_ppCar[racerIndex]
		: 0;
	const SlVector4 position = racer->GetPhysPosition();
	float best = FLT_MAX;
	float bestAlong = 0.0f;
	SlVector4 closest = SlVec(cZero);
	const SePtr<SeInstanceSplineNode> spline = SeApp::ms_pSingleton->FindNodeByUid(m_zones[zone].m_gateId, 1, 1);
	if (spline.Get() != 0)
	{
		SlVector4 tangent;
		SlVector4 from = spline->GetSplinePos(0.0f, &tangent);
		for (unsigned int i = 1; i < 100; ++i)
		{
			float at = static_cast<float>(i) / 100.0f;
			if (at < 0.0f)
			{
				at = 0.0f;
			}
			else if (at > 1.0f)
			{
				at = 1.0f;
			}
			const SlVector4 to = spline->GetSplinePos(at, &tangent);
			const SlVec piece = SlVec(to) - SlVec(from);
			const float t = Dot3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(from), piece).X() / Dot3(piece, piece).X();
			if (t >= -2.0f && t <= 2.0f)
			{
				const SlVec point = SlVec(from) * (1.0f - t) + SlVec(to) * t;
				const float distance = LengthSq3(point - SlSimdMath::SlVec(position)).X();
				if (distance < best)
				{
					bestAlong = at;
					best = distance;
					closest = point;
				}
			}
			from = to;
		}
		best = sqrtf(best);
		SlSimdMath::SlVec(closest).Store(m_closestSplinePoint);
	}
	along = bestAlong;
	return best;
}

int Race_GameTypeDriftChallenge::GetCurrentZone(Racer* racer)
{
	const unsigned int index = static_cast<unsigned int>(racer->m_index);
	const int current = m_racers[index].m_zoneGates;
	if (racer->IsDrifting() == 0)
	{
		return current;
	}
	float along = 0.0f;
	int zone = current;
	if (current >= 0)
	{
		const float distance = GetDistanceFromSpline(index, current, along);
		if (!(distance > GetSplineWidthAtDistance(along, GetZoneWidth(current), GetZoneWidthMax(current))))
		{
			return current;
		}
		zone = -1;
	}
	for (unsigned int i = 0; i < m_numGates; ++i)
	{
		const float distance = GetDistanceFromSpline(index, i, along);
		if (distance < GetSplineWidthAtDistance(along, GetZoneWidth(i), GetZoneWidthMax(i)))
		{
			return static_cast<int>(i);
		}
	}
	return zone;
}

// A racer drifting in a zone: the zone coloured, the effect on, the drift's time counted. Staying in
// one zone adds up the time and distance; a new zone shows the drift's score first. Out of the zone
// or not drifting the effect stops, and time out of a drift is counted.
void Race_GameTypeDriftChallenge::UpdateCurrentZone(int racerIndex, float dt)
{
	const int zone = GetCurrentZone(RaceHandler::GetCar(racerIndex));
	const int lastZone = m_racers[racerIndex].m_zoneGates;
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	SlSimdMath::SlVec position(&racer->GetPhysPosition().X());
	const int drifting = racer->IsDrifting();
	float driftTime = 0.0f;
	if (drifting == 0 || zone < 0)
	{
		m_effects[racerIndex].Stop();
		if (drifting == 0)
		{
			m_racers[racerIndex].m_timeNotDrifting += dt;
		}
		m_racers[racerIndex].m_zoneGates = -1;
	}
	else
	{
		position = SlSimdMath::SlVec(m_closestSplinePoint);
		m_racers[racerIndex].m_timeNotDrifting = 0.0f;
		SetColourZone(zone, racerIndex);
		m_effects[racerIndex].Start(0.0f);
		if (zone != lastZone)
		{
			m_racers[racerIndex].m_zoneGates = zone;
		}
		else
		{
			if (m_racers[racerIndex].m_zone == m_racers[racerIndex].m_zoneGates)
			{
				m_racers[racerIndex].m_gateTime += dt;
				if (m_racers[racerIndex].m_gateTime2 > 0.0f)
				{
					const SlSimdMath::SlVec moved = SlSimdMath::SlVec(m_closestSplinePoint) - SlSimdMath::SlVec(m_racers[racerIndex].m_vector);
					m_racers[racerIndex].m_zoneTime += SlSimdMath::Sqrt(SlSimdMath::LengthSq3(moved)).X();
				}
			}
			else
			{
				m_racers[racerIndex].m_gateTime = 0.0f;
				m_racers[racerIndex].m_zoneTime = 0.0f;
				m_racers[racerIndex].m_zone = m_racers[racerIndex].m_zoneGates;
				ShowDriftScore(racerIndex);
			}
			driftTime = m_racers[racerIndex].m_gateTime2 + dt;
		}
	}
	m_racers[racerIndex].m_gateTime2 = driftTime;
	position.Store(m_racers[racerIndex].m_vector);
}

// The drift challenge: the track base, its 256 zone records (0x90 bytes each) and 12 particle effects (0xE0 bytes
// each) made in place, then its state: no zones, the game nodes off, not over, not succeeded, the leader's lap 0,
// the HUD flag and another flag set, one field -1, one field 0 and the network seed 1234.

Race_GameTypeDriftChallenge::Race_GameTypeDriftChallenge()
{
	m_unknownD06C = 0.0f;
	m_numGates = 0;
	m_nodesOn = 0;
	m_trackSetUp = 0;
	m_gameOverSent = 0;
	m_weaponsGiven = 0;
	m_succeeded = 0;
	m_resetRacers = 1;
	m_leaderLap = 0;
	m_hudFlag = 1;
	m_unknownD068 = -1;
	m_random.Seed(1234);
}

// The drift challenge's destructor releases its scene nodes and resets, then destroys its 12
// particle effects and 256 zone records (last first); the track base's destructor runs after it.

Race_GameTypeDriftChallenge::~Race_GameTypeDriftChallenge()
{
	ReleaseSceneNodes();
	Race_GameTypeDriftChallenge::Reset();
}

// A zone's gate: the gate phantom (under the track's root) and its missed-gate phantom (a child of
// the gate, 10 ahead along its Z), with the drift gate model at the start of the zone's spline and
// the end gate model under the gate phantom, both handed to the entity visibility manager. The
// gate sits at the spline's end, looking along its last hundredth; the drift gate model at its
// start, looking along its first. Without any of the definitions or the spline's frames, or when
// either phantom could not be made, the zone's nodes are all dropped.

bool Race_GameTypeDriftChallenge::CreateSplinePhantom(SeInstanceSplineNode* spline, unsigned int index)
{
	using namespace SlSimdMath;
	DriftChallengeZone& zone = m_zones[index];
	const unsigned int gateHash = FnvHashString("DriftChallenge_Gate");
	const unsigned int missedHash = FnvHashString("DriftChallenge_MissedGate");
	SeDefinitionNode* const gateDefinition = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindDefinition(gateHash).Get();
	SeDefinitionNode* const missedDefinition = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->FindDefinition(missedHash).Get();
	SeDefinitionNode* const driftGateModel =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/driftgate_entity.mb:se_entity_root_driftgate.model").Get();
	SeDefinitionNode* const endGateModel =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/endgate_entity.mb:se_entity_root_endgate.model").Get();
	if (gateDefinition != 0 && missedDefinition != 0 && driftGateModel != 0 && endGateModel != 0 && spline->m_frames.GetSize() != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
		zone.m_gate = SePtr<TriggerPhantomInstanceNode>(gateDefinition->Instance(0, root, 0));
		if (zone.m_gate.Get() != 0)
		{
			zone.m_missedGate = SePtr<TriggerPhantomInstanceNode>(missedDefinition->Instance(0, zone.m_gate.Get(), 0));
		}
		zone.m_graphA = static_cast<SeGraphNode*>(0);
		if (zone.m_gate.Get() != 0 && zone.m_missedGate.Get() != 0)
		{
			SlVector4 tangent;
			const SlVector4 start = spline->GetSplinePos(0.0f, &tangent);
			const SlVector4 afterStart = spline->GetSplinePos(0.01f, &tangent);
			const SlVector4 beforeEnd = spline->GetSplinePos(0.99f, &tangent);
			const SlVector4 end = spline->GetSplinePos(1.0f, &tangent);

			const SlVec x = SlVec(cXAxis);
			const SlVec y = SlVec(cYAxis);
			const SlVec z = SlVec(cZAxis);
			const SlVec w = SlVec(cWAxis);
			SlMatrix4 matrix;
			x.Store(matrix.row[0]);
			y.Store(matrix.row[1]);
			z.Store(matrix.row[2]);
			w.Store(matrix.row[3]);
			DriftChallenge_LookAtMatrix(matrix, beforeEnd, end);
			TriggerPhantomInstanceNode* const gate = zone.m_gate.Get();
			SlSimdMath::CopyMatrix(gate->m_local, matrix);
			gate->m_bLocalChanged = 1;
			gate->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(zone.m_gate.Get()->m_initialMatrix, zone.m_gate.Get()->m_local);
			}

			x.Store(matrix.row[0]);
			y.Store(matrix.row[1]);
			z.Store(matrix.row[2]);
			w.Store(matrix.row[3]);
			matrix.row[3].Z() = 10.0f;
			TriggerPhantomInstanceNode* const missedGate = zone.m_missedGate.Get();
			SlSimdMath::CopyMatrix(missedGate->m_local, matrix);
			missedGate->m_bLocalChanged = 1;
			missedGate->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(zone.m_missedGate.Get()->m_initialMatrix, zone.m_missedGate.Get()->m_local);
			}

			zone.m_gate->m_messageHashes[0] = HASH_CollectAnObject;
			zone.m_missedGate->m_messageHashes[0] = HASH_CollectAnObject;

			zone.m_graphB = SePtr<SeGraphNode>(endGateModel->Instance(0, zone.m_gate.Get(), 1));
			DriftChallenge_LookAtMatrix(matrix, start, afterStart);
			zone.m_graphA = SePtr<SeGraphNode>(driftGateModel->Instance(0, root, 1));
			SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(zone.m_graphA.Get())->m_local, matrix);
			static_cast<SeInstanceTransformNode*>(zone.m_graphA.Get())->m_bLocalChanged = 1;
			static_cast<SeInstanceTransformNode*>(zone.m_graphA.Get())->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(zone.m_graphA.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(zone.m_graphA.Get())->m_local);
			}
			if (zone.m_graphB.Get() != 0)
			{
				EntityVisibilityManager::ms_Singleton.AddEntity(zone.m_graphB.Get(), 3, 1, 0);
			}
			if (zone.m_graphA.Get() != 0)
			{
				EntityVisibilityManager::ms_Singleton.AddEntity(zone.m_graphA.Get(), 3, 1, 0);
			}
			if (zone.m_graphB.Get() != 0)
			{
				zone.m_graphB->SetTag("Gate_On");
			}
			zone.m_graphC = static_cast<SeGraphNode*>(0);
			return true;
		}
	}
	zone.m_missedGate = static_cast<TriggerPhantomInstanceNode*>(0);
	zone.m_gate = static_cast<TriggerPhantomInstanceNode*>(0);
	zone.m_entity = static_cast<SeInstanceEntityNode*>(0);
	zone.m_graphA = static_cast<SeGraphNode*>(0);
	zone.m_graphB = static_cast<SeGraphNode*>(0);
	zone.m_graphC = static_cast<SeGraphNode*>(0);
	return false;
}

// Of the folders under a spline the one tagged with the event's class (or the class-less
// "Class_1") is rendered, the others not; the decal entity first in each folder follows along and
// is handed to the visibility manager. The last shown decal entity is returned.

SePtr<SeInstanceEntityNode> Race_GameTypeDriftChallenge::EnableRenerForDifficulty(SeInstanceSplineNode* spline, unsigned int)
{
	const int difficulty = Race_GameTypeBase::GetWtEventDiff();
	const char* const anyClass[4] = { "Class_1", "Class_1", "Class_1", "Class_1" };
	const char* const eventClass[4] = { "Class_C", "Class_B", "Class_A", "Class_AS" };
	SeInstanceEntityNode* shown = 0;
	if (spline != 0)
	{
		SePtr<SeGraphNode > child = spline->m_pFirstChild;
		while (child.Get() != 0)
		{
			SeGraphNode* const folder = child.Get();
			if (folder->IsA(SeInstanceFolderNode::m_SE_RTTI))
			{
				const char* const tag = folder->GetTag();
				if (strcmp(tag, eventClass[difficulty]) == 0 || strcmp(tag, anyClass[difficulty]) == 0)
				{
					folder->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
					SeGraphNode* const entity = folder->m_pFirstChild.Get();
					if (entity != 0 && entity->DerivesFrom(SeInstanceEntityDecalsNode::m_SE_RTTI) != 0)
					{
						shown = static_cast<SeInstanceEntityNode*>(static_cast<SeInstanceNode*>(entity));
						entity->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
					}
				}
				else
				{
					folder->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
				}
				// the folder's first child is looked at again
				SeGraphNode* const decals = folder->m_pFirstChild.Get();
				if (decals != 0 && decals->DerivesFrom(SeInstanceEntityDecalsNode::m_SE_RTTI) != 0)
				{
					EntityVisibilityManager::ms_Singleton.AddEntity(decals, 3, 2, 0);
				}
			}
			SePtr<SeGraphNode > next = child->m_pNextSibling;
			child = next;
		}
	}
	return SePtr<SeInstanceEntityNode>(shown);
}

bool Race_GameTypeDriftChallenge::CreateSplinesFromPhantom(SeInstanceSplineNode* spline, char* category)
{
	if (spline == 0)
	{
		return false;
	}
	const unsigned int id = spline->m_uid;
	if (!CreateSplineFromDataBase(m_numGates, 0, 0, category, id) || !CreateSplinePhantom(spline, m_numGates))
	{
		return true;
	}
	m_zones[m_numGates].m_gate.Get()->m_linkUids[0] = id;
	const SePtr<SeInstanceEntityNode> entity(EnableRenerForDifficulty(spline, 1).Get());
	m_zones[m_numGates].m_entity = entity;
	m_zones[m_numGates].m_gateId = id;
	m_zones[m_numGates].m_active = 0;
	++m_numGates;
	return true;
}

void Race_GameTypeDriftChallenge::SetupSplines(SePtr<SeInstanceNode> folder)
{
	SeInstanceNode* const node = folder.Get();
	if (node == 0)
	{
		return;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	for (SePtr<SeNodeBase> child(node->m_pFirstChild.Get()); child.Get() != 0; child = SePtr<SeNodeBase>(static_cast<SeGraphNode*>(child.Get())->m_pNextSibling.Get()))
	{
		SeNodeBase* const spline = child.Get();
		if (spline->IsA(SeInstanceSplineNode::m_SE_RTTI))
		{
			CreateSplinesFromPhantom(static_cast<SeInstanceSplineNode*>(spline), const_cast<char*>("Driftchallenge"));
		}
	}
}

void Race_GameTypeDriftChallenge::SetupTrackByFolder(char* trackName)
{
	m_numGates = 0;
	// one folder pointer serves the track, the weapons and the hidden folder; another the targets and pickups
	SePtr<SeInstanceNode> folder = SePtr<SeGraphNode >(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(trackName));
	if (folder.Get() != 0)
	{
		folder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	const SePtr<SeInstanceNode> zones(FindTrackFolder(trackName, "DriftChallenge_Zones/").Get());
	if (zones.Get() != 0)
	{
		SetupSplines(zones);
	}
	SePtr<SeInstanceNode> trackFolder(FindTrackFolder(trackName, "Targets/").Get());
	if (trackFolder.Get() != 0)
	{
		trackFolder.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	trackFolder = FindTrackFolder(trackName, "DriftChallenge_Pickups/");
	if (trackFolder.Get() != 0)
	{
		trackFolder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	folder = SePtr<SeInstanceNode>(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(SlStringIdHash<22>::Calc("DriftChallengeWeapons", kFnvOffsetBasis)).Get());
	if (folder.Get() != 0)
	{
		folder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	folder = SePtr<SeInstanceNode>(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(0x63867D3Cu).Get());    // FNV "PickUps"
	if (folder.Get() != 0)
	{
		folder.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// Setting up the track: the first time the instance data is loaded (ghosts unless disabled)
// and every racer gets its drift time particle system on its body (half a unit up, stopped);
// the next time every racer gets weapon 0x16.
void Race_GameTypeDriftChallenge::SetupTrack()
{
	if (static_cast<char>(m_nodesOn) == 0)
	{
		return;
	}
	if (m_trackSetUp == 0)
	{
		SetupTrackByFolder(const_cast<char*>(DriftChallenge_FolderName));
		SetGhostMode(EnableCollision == 0);
		SlSimdMath::SlVector4 offset;
		SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.5f, 0.0f, 0.0f)).Store(offset);
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			GameEffectParticleSystem* const effect = &m_effects[i];
			Racer* const car = RaceHandler::GetCar(i);
			effect->OnInstance(car->GetEntity(::eVehicleType_Current),
				"SeDefinitionParticleSystem_DriftTime_01", 0, 1);
			effect->SetParticleSystemWorldTransform(offset, 0);
			effect->Stop();
		}
		m_trackSetUp = 1;
		return;
	}
	if (m_weaponsGiven == 0)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Inventory* const inventory = static_cast<Inventory*>(RaceHandler::GetCar(i)->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0)
			{
				inventory->AddWeapon(::kWPN_BOOST, 0, 0, 0, 0);
			}
		}
		m_weaponsGiven = 1;
	}
}

void Race_GameTypeDriftChallenge::ResetZones()
{
	for (unsigned int i = 0; i < kNumZones; ++i)
	{
		DriftChallengeZone& zone = m_zones[i];
		SeGraphNode* const graphA = zone.m_graphA;
		SeGraphNode* const graphB = zone.m_graphB;
		SeGraphNode* const graphC = zone.m_graphC;
		zone.m_active = 0;
		zone.m_passedMask = 0;
		zone.m_colourMask = 0;
		unsigned int mask = 0;
		for (unsigned int k = 0; k < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++k)
		{
			const Racer* const car = RaceHandler::GetCar(static_cast<int>(k));
			if (car != 0 && car->m_renderMask != 0 && (1u << car->m_view) != 0)
			{
				mask |= car->m_renderMask;
			}
		}
		if (mask != 0)
		{
			if (graphB != 0)
			{
				graphB->ModifyRenderMask(mask, 0, 1);
			}
			if (graphC != 0)
			{
				graphC->ModifyRenderMask(mask, 0, 1);
			}
			if (graphA != 0)
			{
				graphA->ModifyRenderMask(mask, 0, 1);
			}
		}
		const SePtr<SeInstanceSplineNode> spline(static_cast<SeInstanceSplineNode*>(SeApp::ms_pSingleton->FindNodeByUid(zone.m_gateId, 1, 1).Get()));
		const SePtr<SeInstanceEntityNode > entity(EnableRenerForDifficulty(spline.Get(), 0).Get());
		zone.m_entity = entity;
	}
	const SePtr<SeInstanceNode> data = SePtr<SeGraphNode >(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(DriftChallenge_FolderName));
	if (data.Get() != 0)
	{
		data.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
}

void Race_GameTypeDriftChallenge::ResetRacers()
{
	ResetScores();
	ResetZones();
	for (int i = 0; i < 12; ++i)
	{
		m_racers[i].m_timeNotDrifting = 0.0f;
	}
	memset(m_passedGates, 1, 0xC00);
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_closestSplinePoint);
	const int viewports = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		RaceHandler::GetCar(i)->m_statusController.ClearStatus(::status_Eliminated);
		HideDriftScore(i);
		HideGateCounter(i);
		HideTimer(i);
		if (1 < viewports && RaceHandler::GetCar(i)->m_view != Racer::kNoView)
		{
			HUD::MsgParam show(2);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, RaceHandler::GetCar(i)->m_view,
				&show, 1);
		}
	}
	HideAllEliminatedSwipes();
	HideZones();
}

// 0x0078FA10: forwards to ResetZones (0x0078F560)
void Race_GameTypeDriftChallenge::OnPostResetEverything()
{
	ResetZones();
}

// 0x007686C0 folded into Race_GameTypeVersus::GetFinishedReason on PC (identical code)
void Race_GameTypeDriftChallenge::GetFinishedReason(unsigned int racerIndex, unsigned int& reason)
{
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0)
	{
		// 1 finished, 3 eliminated
		reason = ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) | 0x2000000) >> 0x19;
	}
}

void Race_GameTypeDriftChallenge::ModeUpdate(float dt)
{
	Race_GameTypeBase::ModeUpdate(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	SetupTrack();
	if (m_resetRacers != 0)
	{
		ResetRacers();
		m_resetRacers = 0;
	}
	const unsigned int count = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	if (static_cast<unsigned char>(m_gameOverSent) == 0 && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		for (unsigned int i = 0; i < m_numGates; ++i)
		{
			m_zones[i].m_colourMask = 0;
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			UpdateCurrentZone(static_cast<int>(i), dt);
		}
		UpdateLaps();
		UpdateHud();
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}
