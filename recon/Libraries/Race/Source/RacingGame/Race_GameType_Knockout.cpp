#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"

#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectParticleSystem.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Knockout.h"
#include "Libraries/Race/Source/Racer.h"

#include "RacerNavMarker.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"

#include "Libraries/Race/Source/ServiceList.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "RacePosition.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SmsMsgParam.h"
#include <math.h>
#include <stdio.h>
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Race_GameTypeBase.h"
#include <stdlib.h>
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "GameEffectsManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Track.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/HUDObject_GMVersusScore.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The saved tuning values of this file's setup classes (the XML names are the original strings).
// Knockout: every round has a time limit; when it runs out the back marker (the racer in last place among those
// still in) is eliminated. The race time the round started at, the round, the ids + 1 of the eliminated racers
// (12 slots), and whether the event was passed are kept on the mode. The per-round tuning is read from the
// spreadsheet into four arrays of nine. In bomb tag mode the race ends when the leader has done three laps.
// The XML names are the original strings.
// The positions: each racer's sort record says whether it is out (its id + 1 in the eliminated slots) and in which
// slot, its track distance and its index; sorted by the knockout comparator, the racers get scores 100, 99, ... in
// that order.
// The chaser's offset from the racer it chases (in the racer's body space) and its own position. MoveToTarget moves
// the position towards a point by at most speed x time. GetWorldChaseOffset puts the offset into the world by the
// chased racer's body matrix. ResetChaserPosition puts the chaser 50 m back down a racer's racing line, 10 m up
// (tunables), or at the chase offset when there is no racer. UpdateWaiting keeps the chaser at the chase offset at
// the chased racer's speed plus 20 m/s.
// The chaser's states: 0 waits for a target, 1 stops the effects, 2 starts them, 3 waits for its time, 4 executes.
// The state to run is the chaser's own, whatever the caller passes.

static float BackMarkerSpeedAffect = 1.1f;           // 0x00B8A7A0  BackMarkerSpeedAffect
static float LeaderSpeedAffect = 0.9f;               // 0x00B8A7A4  LeaderSpeedAffect
static float AI_SpeedMul = 0.9f;                      // 0x00B8A7B4  AI_SpeedMul
float g_Race_GameTypeKnockout_roundTimeLimit[9] = {
	10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
	10.0f
};          // 0x00B8A73C
float g_Race_GameTypeKnockout_lastPlaceSwapTime[9] = {
	10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
	10.0f
};       // 0x00B8A76C
int Race_GameTypeKnockout::m_BackMarkerTarget = -1;                  // 0x00B8A79C
float g_Race_GameTypeKnockout_warmupTime = 10.0f;                     // 0x00B8A7A8
float g_BackMarker_Height = 1.5f;                                     // 0x00B8A7D4
float g_BackMarker_Distance = -1.6f;                                  // 0x00B8A7D8
float g_BackMarker_WeaveY = 0.5f;                                     // 0x00B8A7DC
float g_BackMarker_WeaveX = 2.0f;                                     // 0x00B8A7E0
float g_BackMarker_PhaseRateY = 3.0f;                                 // 0x00B8A7E4
float g_BackMarker_PhaseRateX = 5.0f;                                 // 0x00B8A7E8
float g_BackMarkerChaser_executeSpeed = 80.0f;                        // 0x00B8A7EC (80; descriptive name)
float g_BackMarkerChaser_ResetHeight = 10.0f;                         // 0x00B8A7F0  (10)
float g_BackMarkerChaser_ResetDistance = -50.0f;                              // 0x00B8A7F4  (-50)
static float Victim_SpeedMul = 1.1f;              // 0x00B8A7B0
float g_Race_GameTypeKnockout_roundStartDelay[9];         // 0x00C4B384
int g_Race_GameTypeKnockout_roundAIProfile[9];            // 0x00C4B3B4
static int SuccessPosition;                                 // 0x00C4B3E4
int g_BOMB_TAG_MODE;                                                         // 0x00C4B380

namespace
{
	const unsigned int kNumEliminatedSlots = 12;

	// Guessed: the name.
	enum
	{
		kModeEvent_ResetTimer = 0x200
	};
	const unsigned int kBombTagLaps = 3;

	const float kChaseDelay = 3.0f;
	const float kChaseHeading = -1.5707964f;

	const int kCamera_Eliminated = 4;
	const float kEliminatedMessageTime = 2.0f;

	const unsigned int kMaxCandidates = 32;

	const float kBackMarkerMessageTime = 2.0f;

	const float kBombPassGuard = 2.0f;
	const double kPulseRate = 4.0;
	const double kPulseAmplitude = 0.5;
	const double kPulseBase = 1.5;

	// the back marker chaser's state (m_state, BackMarkerChaser::UpdateState): idle until it has a target, then placed and its effects started, waiting, executing; a new target or the end of an execution stops the effects (guessed names)
	enum ChaserState
	{
		kChaserState_Idle = 0,
		kChaserState_Stop = 1,
		kChaserState_Start = 2,
		kChaserState_Waiting = 3,
		kChaserState_Executing = 4
	};

	struct KnockoutSortRecord
	{
		int eliminated;
		unsigned int slot;
		float distance;
		int racer;
	};
}

static float WarmupTime = 10.0f;                 // 0x00B8A7AC (the warm-up time copied by ResetState; descriptive name)

// Loading the tuning file and the chaser's update after integration (BackMarkerChaser::Update is inlined: the chase
// offset, then the state's update).
static const char* SetupSpreadsheet = "GameData\\Knockout_Tuning.dat"; // 0x00B8A738  "GameData\\Knockout_Tuning.dat"

// Bomb tag: when the bomb carrier touches another racer (and the 2 s guard has run out) the host passes the bomb:
// the round timer is reset for the other racer and the carrier gets scoring message HASH_Score_KnockoutLatepass with the time that
// was left.
// The mini map: the racers out (and the back marker) are drawn as such, and the back marker gets an extra pulsing
// face icon (the face, shown, the position and the scale; items are 0x40 bytes); the pulse phase runs at 4 / s of the
// clock.

int __cdecl KnockoutPositionCompare(const void* a, const void* b);     // 0x00795880

// whether the racer has been knocked out (the list holds racer indices plus one; in line everywhere on PC)
bool Race_GameTypeKnockout::IsEliminated(unsigned int racer)
{
	for (unsigned int i = 0; i < kNumEliminatedSlots; ++i)
	{
		if (static_cast<unsigned int>(m_eliminated[i]) == racer + 1)
		{
			return true;
		}
	}
	return false;
}

// the racer's place in the list, the list size when it is not there
unsigned int Race_GameTypeKnockout::GetEliminatedRound(unsigned int racer)
{
	for (unsigned int i = 0; i < kNumEliminatedSlots; ++i)
	{
		if (static_cast<unsigned int>(m_eliminated[i]) == racer + 1)
		{
			return i;
		}
	}
	return kNumEliminatedSlots;
}

void Race_GameTypeKnockout::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "AI_SpeedMul", &AI_SpeedMul, flags, 0.5f, 1.5f, 0.001f);
		SlXML::AccessF32(parent, "BackMarkerSpeedAffect", &BackMarkerSpeedAffect, flags, 0.0f, 2.0f, 0.01f);
		SlXML::AccessF32(parent, "LeaderSpeedAffect", &LeaderSpeedAffect, flags, 0.0f, 2.0f, 0.01f);
	}
}

void Race_GameTypeKnockout::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "knockout";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SerialiseModeXmlSheet(group, flags);
	}
}

void Race_GameTypeKnockout::PopulateSetup(ExcelData* data, const char* sheet, unsigned int index)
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
	g_Race_GameTypeKnockout_warmupTime = column->GetFloat("Warmup_time", 0.0f);
	Victim_SpeedMul = column->GetFloat("BackMarker_SpeedMul", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[0] = 0.0f;
	g_Race_GameTypeKnockout_roundTimeLimit[0] = column->GetFloat("Round_1_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[0] = column->GetInt("Round_1_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[0] = column->GetFloat("last_place_swap_time_1", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[1] = column->GetFloat("Round_2_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[1] = column->GetFloat("Round_2_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[1] = column->GetInt("Round_2_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[1] = column->GetFloat("last_place_swap_time_2", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[2] = column->GetFloat("Round_3_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[2] = column->GetFloat("Round_3_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[2] = column->GetInt("Round_3_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[2] = column->GetFloat("last_place_swap_time_3", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[3] = column->GetFloat("Round_4_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[3] = column->GetFloat("Round_4_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[3] = column->GetInt("Round_4_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[3] = column->GetFloat("last_place_swap_time_4", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[4] = column->GetFloat("Round_5_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[4] = column->GetFloat("Round_5_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[4] = column->GetInt("Round_5_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[4] = column->GetFloat("last_place_swap_time_5", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[5] = column->GetFloat("Round_6_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[5] = column->GetFloat("Round_6_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[5] = column->GetInt("Round_6_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[5] = column->GetFloat("last_place_swap_time_6", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[6] = column->GetFloat("Round_7_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[6] = column->GetFloat("Round_7_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[6] = column->GetInt("Round_7_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[6] = column->GetFloat("last_place_swap_time_7", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[7] = column->GetFloat("Round_8_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[7] = column->GetFloat("Round_8_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[7] = column->GetInt("Round_8_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[7] = column->GetFloat("last_place_swap_time_8", 0.0f);
	g_Race_GameTypeKnockout_roundStartDelay[8] = column->GetFloat("Round_9_Start_delay", 0.0f);
	g_Race_GameTypeKnockout_roundTimeLimit[8] = column->GetFloat("Round_9_Time_limit", 0.0f);
	g_Race_GameTypeKnockout_roundAIProfile[8] = column->GetInt("Round_9_AIProfile", 0);
	g_Race_GameTypeKnockout_lastPlaceSwapTime[8] = column->GetFloat("last_place_swap_time_9", 0.0f);
	SuccessPosition = column->GetInt("SuccessPosition", 0);
}

// The chaser's effects follow it: the icon node faces the point ten metres ahead
// of its racer (axes scaled 0.5 / 0.5 / 0.3), the particle system just sits there.

namespace
{
	// v through a matrix: (w * r3 + y * r1) + (z * r2 + x * r0)
	// kept: the sum order, not SlSimdMath::Transform's ((z + x) + (y + w))
	inline SlSimdMath::SlVec TransformRows(const SlSimdMath::SlVec& v, const SlSimdMath::SlMatN& m)
	{
		using namespace SlSimdMath;
		return (SplatW(v) * m.r3 + SplatY(v) * m.r1) + (SplatZ(v) * m.r2 + SplatX(v) * m.r0);
	}
}

// racers still in first, furthest along first; eliminated racers after them, the latest
// eliminated (the higher slot) first, then by distance
int __cdecl KnockoutPositionCompare(const void* a, const void* b)
{
	const KnockoutSortRecord* const ra = static_cast<const KnockoutSortRecord*>(a);
	const KnockoutSortRecord* const rb = static_cast<const KnockoutSortRecord*>(b);
	if (ra->eliminated != 0 && rb->eliminated == 0)
	{
		return 1;
	}
	if (ra->eliminated != 0 || rb->eliminated != 0)
	{
		if (ra->eliminated == 0)
		{
			return -1;
		}
		if (ra->slot < rb->slot)
		{
			return 1;
		}
		if (ra->slot > rb->slot)
		{
			return -1;
		}
	}
	if (ra->distance < rb->distance)
	{
		return 1;
	}
	if (ra->distance > rb->distance)
	{
		return -1;
	}
	return 0;
}

unsigned int Race_GameTypeKnockout::Succeeded(int)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	return m_succeeded;
}

float Race_GameTypeKnockout::GetRoundTimeRemaining()
{
	return g_Race_GameTypeKnockout_roundTimeLimit[m_round] + m_roundStartTime -
		RaceHandler::m_RaceTime.m_fTime;
}

// the id + 1 of the racer in last place among those still in the race, 0 when there is none
int Race_GameTypeKnockout::GetBackMarkerId()
{
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	int backMarker = 0;
	int worstPosition = -1;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if (IsEliminated(i))
		{
			continue;
		}
		const int position = RaceHandler::GetCurrentPosition(i);
		if (position > worstPosition)
		{
			backMarker = i + 1;
			worstPosition = position;
		}
	}
	return backMarker;
}

int Race_GameTypeKnockout::CountActiveHumans()
{
	int count = 0;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
	{
		if (IsEliminated(i))
		{
			continue;
		}
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI)
		{
			++count;
		}
	}
	return count;
}

void Race_GameTypeKnockout::SendMessage_ResetTimer(unsigned int racer)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	SendNetMessage_RaceModeEvent(racer, kModeEvent_ResetTimer, 0, 0);
}

// the racer in the best place that is still in the race (0 when every one is out)
int Race_GameTypeKnockout::GetLeadingLacer()
{
	const RacePosition* position = RaceHandler::m_pRacePositions;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i, ++position)
	{
		if (!IsEliminated(position->m_racer))
		{
			return position->m_racer;
		}
	}
	return 0;
}

// bomb tag: the race ends once the leader has completed three laps
void Race_GameTypeKnockout::UpdateLaps()
{
	if (g_BOMB_TAG_MODE == 0)
	{
		return;
	}
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	if (m_gameOverSent != 0)
	{
		return;
	}
	const int leader = GetLeadingLacer();
	Racer* const racer = RaceHandler::GetCar(leader);
	if (static_cast<unsigned int>(racer->m_pRacerStats->m_currentLap) < kBombTagLaps)
	{
		return;
	}
	m_gameOverSent = 1;
	if (leader == m_BackMarkerTarget)
	{
		racer->HandleScoringMessage(HASH_Score_EndingKnockoutCarriedbomb, 0, 1);
	}
	if (m_gameOverSent == 0)
	{
		SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions->m_racer, ::eRaceModeEvent_GameWon, 0, 0);
		m_gameOverSent = 1;
	}
}

unsigned int Race_GameTypeKnockout::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int count, unsigned int view)
{
	const unsigned int used = Race_GameTypeBase::UpdateMiniMapIcons(items, count, view);
	if (items == 0)
	{
		return used;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const unsigned int show = (i == m_BackMarkerTarget || IsEliminated(i)) ? 0 : 1;
		RaceHandler::m_pWorld->m_pMiniMapManager->SetRacerDisplay(view, static_cast<unsigned int>(i), show);
	}
	HUD::Minimap_Item& item = items[used];
	item.m_shown = 0;
	const int target = m_BackMarkerTarget;
	if (target < 0 || IsEliminated(target))
	{
		return used + 1;
	}
	const float phase = static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * kPulseRate + m_chaseHeading);
	m_chaseHeading = phase;
	const float pulse = static_cast<float>(sin(phase));
	item.m_shown = 1;
	item.m_position = RaceHandler::GetCar(target)->GetPhysPosition();
	item.m_scale = static_cast<float>(pulse * kPulseAmplitude + kPulseBase);
	item.m_icon = VersusGetFaceHash(static_cast<unsigned int>(m_BackMarkerTarget));
	return used + 1;
}

void Race_GameTypeKnockout::ShowRoundTimer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		if (view == Racer::kNoView || IsEliminated(i))
		{
			continue;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, view, 0, 0);
	}
}

void Race_GameTypeKnockout::HideRoundTimer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		if (view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, view, 0, 0);
		}
	}
}

void Race_GameTypeKnockout::UpdateRoundTimer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		if (view == Racer::kNoView)
		{
			continue;
		}
		float remaining = g_Race_GameTypeKnockout_roundTimeLimit[m_round] + m_roundStartTime - RaceHandler::m_RaceTime.m_fTime;
		if (remaining < 0.0f)
		{
			remaining = 0.0f;
		}
		const HUD::MsgParam params[4] = { HUD::MsgParam(remaining), HUD::MsgParam(0), HUD::MsgParam(0), HUD::MsgParam(HUD::TimerFormat_Floor) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, view, params, 4);
	}
}

void Race_GameTypeKnockout::UpdateGameOverCheck()
{
	if (static_cast<unsigned int>(m_round) < RaceHandler::m_iNumActiveRacers - 1U)
	{
		// every human is out
		if (CountActiveHumans() == 0 && m_gameOverSent == 0)
		{
			SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions->m_racer, ::eRaceModeEvent_GameWon, 0, 0);
			m_gameOverSent = 1;
		}
	}
	else if (m_gameOverSent == 0)
	{
		SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions->m_racer, ::eRaceModeEvent_GameWon, 0, 0);
		m_gameOverSent = 1;
	}
}

// the racer index in the worst place that is still in the race, -1 when there is none
int Race_GameTypeKnockout::GetBackMarkerRacer()
{
	for (int i = RaceHandler::m_iNumActiveRacers - 1; i >= 0; --i)
	{
		const RacePosition& position = RaceHandler::m_pRacePositions[i];
		if (!IsEliminated(RaceHandler::GetCar(position.m_racer)->m_index))
		{
			return position.m_racer;
		}
	}
	return -1;
}

float Race_GameTypeKnockout::GetVehicleClassMul(Racer* racer, float value)
{
	float multiplier = 1.0f;
	const int id = racer->m_index;
	if (IsEliminated(id))
	{
		return value * 0.5f;
	}
	if (racer->IsUnderAiControl())
	{
		return AI_SpeedMul * value;
	}
	if (id == m_BackMarkerTarget)
	{
		return Victim_SpeedMul * value;
	}
	const int backMarker = GetBackMarkerRacer();
	if (RaceHandler::GetCurrentPosition(id) == 0)
	{
		multiplier = LeaderSpeedAffect;
	}
	else if (racer->m_index == backMarker)
	{
		multiplier = BackMarkerSpeedAffect;
	}
	return multiplier * value;
}

void BackMarkerChaser::UpdateRacerChaseOffset(float dt)
{
	m_phaseA = m_phaseA + dt * g_BackMarker_PhaseRateX;
	m_phaseB = m_phaseB + g_BackMarker_PhaseRateY * dt;
	const float x = sinf(m_phaseA) * g_BackMarker_WeaveX;
	const float weave = sinf(m_phaseB) * g_BackMarker_WeaveY;
	SlSimdMath::SlVec(x, weave + g_BackMarker_Height, g_BackMarker_Distance, 0.0f).Store(m_vectorA);
}

void BackMarkerChaser::MoveToTarget(SlSimdMath::SlVector4& target, float dt, float speed)
{
	using namespace SlSimdMath;
	SlVector4& position = m_vectorB;
	float step = dt * speed;
	const SlVec d = SlVec(target) - position;
	const float distance = Sqrt(Dot3(d, d)).X();
	const SlVec direction = SplatX(InvLength(Dot3(d, d))) * d;
	if (step > distance)
	{
		step = distance;
	}
	(SlVec::Splat(step) * direction + position).Store(position);
}

void Race_GameTypeKnockout::SortCurrentPositions(RacePosition* positions)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	KnockoutSortRecord records[12];
	for (int i = 0; i < count; ++i)
	{
		records[i].distance = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
		records[i].racer = i;
		records[i].eliminated = IsEliminated(i);
		records[i].slot = GetEliminatedRound(i);
	}
	qsort(records, static_cast<size_t>(count), sizeof(KnockoutSortRecord), KnockoutPositionCompare);
	for (int i = 0; i < count; ++i)
	{
		positions[i].m_racer = records[i].racer;
		positions[i].m_key = 100.0f - static_cast<float>(i);
	}
}

void Race_GameTypeKnockout::UpdateCurrentPositions(RacePosition* positions)
{
	SortCurrentPositions(positions);
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

// succeeded when a human finishes in SuccessPosition or better
void Race_GameTypeKnockout::SetSucceeded()
{
	m_succeeded = 0;
	RacePosition positions[16];
	SortCurrentPositions(positions);
	const int successPosition = SuccessPosition;
	for (int place = 0; place < RaceHandler::m_iNumActiveRacers; ++place)
	{
		const int control = RaceHandler::GetCar(positions[place].m_racer)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && place <= successPosition)
		{
			m_succeeded = 1;
		}
	}
}

// the warm-up marker hidden (ShowMarkerIcon shows it)
void Race_GameTypeKnockout::HideMarkerIcon()
{
	SeNodeBase* const node = m_pWarmupNode.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
}

void Race_GameTypeKnockout::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (g_BOMB_TAG_MODE == 0)
	{
		return;
	}
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	if (!(m_ghostHitTimer <= 0.0f) || first == 0 || second == 0)
	{
		return;
	}
	m_ghostHitTimer = kBombPassGuard;
	const int firstId = first->m_index;
	const int secondId = second->m_index;
	if (firstId == secondId)
	{
		return;
	}
	SMS::MsgParam remaining(GetRoundTimeRemaining());
	Racer* carrier = second;
	if (firstId == m_BackMarkerTarget)
	{
		carrier = first;
		SendMessage_ResetTimer(static_cast<unsigned int>(secondId));
	}
	else if (secondId == m_BackMarkerTarget)
	{
		SendMessage_ResetTimer(static_cast<unsigned int>(firstId));
	}
	else
	{
		return;
	}
	if (carrier != 0)
	{
		carrier->HandleScoringMessage(HASH_Score_KnockoutLatepass, &remaining, 1);
	}
}

// the round clock restarts (or, near the end of a round, is put back to the last-place swap
// time) and the chaser goes after the new target
void Race_GameTypeKnockout::ResetTimer(unsigned int target)
{
	if (g_BOMB_TAG_MODE != 0)
	{
		m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
	}
	else
	{
		const float remaining = g_Race_GameTypeKnockout_roundTimeLimit[m_round] + m_roundStartTime - RaceHandler::m_RaceTime.m_fTime;
		if (remaining < g_Race_GameTypeKnockout_lastPlaceSwapTime[m_round])
		{
			float spent = g_Race_GameTypeKnockout_roundTimeLimit[m_round] - g_Race_GameTypeKnockout_lastPlaceSwapTime[m_round];
			if (spent < 0.0f)
			{
				spent = 0.0f;
			}
			m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
			m_roundStartTime = m_roundStartTime - spent;
		}
	}
	m_BackMarkerTarget = static_cast<int>(target);
	m_chaseDelay = kChaseDelay;
	m_chaseHeading = kChaseHeading;
	m_chaser.m_target = target;
	if (m_chaser.m_state != kChaserState_Executing)
	{
		m_chaser.m_state = kChaserState_Stop;
	}
}

// the chaser closes in on the racer; when the time is up it chases again
void BackMarkerChaser::UpdateExecuting(float dt)
{
	Racer* const racer = RaceHandler::GetCar(m_racer);
	SlSimdMath::SlVector4 position = racer->GetPhysPosition();
	MoveToTarget(position, dt, g_BackMarkerChaser_executeSpeed);
	const float left = m_executeTime - dt;
	m_executeTime = left;
	if (!(!(left <= 0.0f)))
	{
		m_state = kChaserState_Stop;
	}
}

SlSimdMath::SlVector4 BackMarkerChaser::GetWorldChaseOffset()
{
	const Racer* const racer = RaceHandler::GetCar(m_racer);
	const SlBody* const body = const_cast<Racer*>(racer)->GetPhysicsBody();
	SlSimdMath::SlVector4 world;
	SlSimdMath::TransformPoint(SlSimdMath::SlVec(m_vectorA), body->m_worldTransform).Store(world);
	return world;
}

void BackMarkerChaser::ResetChaserPosition(unsigned int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	NavRacingLineLocation location;
	SlSimdMath::SlVector4 position = GetWorldChaseOffset();
	NavRacingLineTracker* const tracker = racer != 0 ? &racer->m_lineTracker : 0;
	if (tracker != 0)
	{
		float along;
		tracker->GetPointDownRacingLine(g_BackMarkerChaser_ResetDistance, &location, &along, 0, 0);
		location.m_across = 0.5f;
		position = location.LocalToWorldSurface()->m_position;
		position.Y() = g_BackMarkerChaser_ResetHeight + position.Y();
	}
	m_vectorB = position;
}

void Race_GameTypeKnockout::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
}

int Race_GameTypeKnockout::GetNextVictimId()
{
	if (m_BackMarkerTarget != -1)
	{
		return 0;
	}
	int candidates[kMaxCandidates];
	unsigned int count = 0;
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int id = 0; id < racers; ++id)
	{
		const int control = RaceHandler::GetCar(id)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && !IsEliminated(id))
		{
			candidates[count++] = static_cast<int>(id);
		}
	}
	if (count == 0)
	{
		for (unsigned int id = 0; id < racers; ++id)
		{
			if (!IsEliminated(id))
			{
				candidates[count++] = static_cast<int>(id);
			}
		}
	}
	unsigned int random = m_random.genrand_u32();
	const signed char pick = static_cast<signed char>(static_cast<int>(static_cast<signed char>(random)) % static_cast<int>(static_cast<signed char>(count)));
	return candidates[pick] + 1;
}

void Race_GameTypeKnockout::UpdateRace(float)
{
	const float remaining = g_Race_GameTypeKnockout_roundTimeLimit[m_round] + m_roundStartTime - RaceHandler::m_RaceTime.m_fTime;
	const int id = (g_BOMB_TAG_MODE != 0 ? GetNextVictimId() : GetBackMarkerId()) - 1;
	if (id >= 0)
	{
		const int last = m_lastBackMarker;
		if (m_BackMarkerTarget == -1 || last != id)
		{
			if (last != -1)
			{
				const GenHashTable_AnimationHashes relieved = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
				RaceHandler::GetCar(last)->RequestRacerReaction(relieved, 0.0f, 1);
			}
			const GenHashTable_AnimationHashes shocked = static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLast);
			RaceHandler::GetCar(id)->RequestRacerReaction(shocked, 0.0f, 1);
			if (m_lastBackMarker != -1)
			{
				char text[256];
				sprintf(text, "BACKMARKER CHANGED");
				for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
				{
					ShowMessageText(text, kBackMarkerMessageTime, i, 0, 0, 1);
				}
			}
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				const int control = racer->m_control;
				const unsigned int view = racer->m_view;
				if (control != EControlType_AI && control != EControlType_RemoteAI && view != Racer::kNoView)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_PULSE, view, 0, 0);
				}
			}
			if (!Network_IsNetworkGame() || Network_AmIHost())
			{
				SendNetMessage_RaceModeEvent(id, kModeEvent_ResetTimer, 0, 0);
			}
			m_BackMarkerTarget = id;
		}
		m_lastBackMarker = id;
	}
	if (remaining <= 0.0f)
	{
		m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
		const int target = m_BackMarkerTarget;
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SendNetMessage_RaceModeEvent(target, ::eRaceModeEvent_Eliminated, 0, 0);
		}
	}
	const int target = m_BackMarkerTarget;
	if (target >= 0)
	{
		RaceHandler::GetCar(target)->GetPhysPosition();
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
		}
	}
}

// The particle effect stops and the icon hides, and the chaser goes back to its first state.
void BackMarkerChaser::StopEffects(float)
{
	if (m_pEffect != 0 && m_pEffect->GetSystem()->Get() != 0)
	{
		m_pEffect->Stop();
	}
	SeInstanceTransformNode* const icon = m_pIcon.Get();
	if (icon != 0)
	{
		icon->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	m_state = kChaserState_Idle;
}

// the race is over: the marker goes, the result is set and the game over counts as sent
// every racer's three models go back to their own colour
void Race_GameTypeKnockout::ResetGhostEffects()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		SePtr<SeGraphNode> first(racer->m_models[::eVehicleType_Car].m_pEntity.Get());
		SePtr<SeGraphNode> second(racer->m_models[::eVehicleType_Boat].m_pEntity.Get());
		SePtr<SeGraphNode> third(racer->m_models[::eVehicleType_Plane].m_pEntity.Get());
		const SlColourfRGBA white(1.0f, 1.0f, 1.0f, 1.0f);
		SeInstanceEntityNode::SetColourMul(first, white, 1, 1);
		const SlColourfRGBA white2(1.0f, 1.0f, 1.0f, 1.0f);
		SeInstanceEntityNode::SetColourMul(second, white2, 1, 1);
		const SlColourfRGBA white3(1.0f, 1.0f, 1.0f, 1.0f);
		SeInstanceEntityNode::SetColourMul(third, white3, 1, 1);
	}
}

void Race_GameTypeKnockout::Completed(int)
{
	if (m_chaser.m_pEffect != 0 && *m_chaser.m_pEffect->GetSystem() != 0)
	{
		m_chaser.m_pEffect->Stop();
	}
	if (m_chaser.m_pIcon.Get() != 0)
	{
		m_chaser.m_pIcon.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	SetSucceeded();
	m_gameOverSent = 1;
}

// a human that is out watches; the car is faded
void Race_GameTypeKnockout::RemoveBackMarker(unsigned int id)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(id));
	if (CountActiveHumans() == 0)
	{
		return;
	}
	racer->m_statusController.SetStatus(::status_Eliminated, kStatusForever);
	racer->m_pGameCamera->SwitchTo(kCamera_Eliminated);
	SePtr<SeGraphNode> entity(racer->GetEntity(::eVehicleType_Current));
	const SlColourfRGBA fade(1.0f, 1.0f, 1.0f, 0.5f);
	SeInstanceEntityNode::SetColourMul(entity, fade, 1, 1);
	if (g_BOMB_TAG_MODE != 0)
	{
		m_BackMarkerTarget = -1;
	}
}

void Race_GameTypeKnockout::EliminateBackMarker(unsigned int id)
{
	const int round = m_round;
	m_eliminated[round] = static_cast<int>(id) + 1;
	m_round = round + 1;
	m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
	Racer* const victim = RaceHandler::GetCar(static_cast<int>(id));
	const char* name = "Unknown";
	if (victim != 0 && victim->m_pRacerInfo != 0)
	{
		name = victim->m_pRacerInfo->m_pDisplayName;
	}
	char text[256];
	sprintf(text, "Eliminated - %s", name);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		ShowMessageText(text, kEliminatedMessageTime, i, 0, 0, 1);
	}
	m_chaser.m_executeTime = 1.0f;
	m_chaser.m_state = kChaserState_Executing;
	RemoveBackMarker(id);
	const int next = m_round;
	m_roundDelay = g_Race_GameTypeKnockout_roundStartDelay[next];
	m_roundAIProfile = g_Race_GameTypeKnockout_roundAIProfile[next];
	WarmupTime = m_roundDelay;
	m_modeState = KnockoutModeState_Start;
	HideRoundTimer();
	const GenHashTable_AnimationHashes reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLast);
	RaceHandler::GetCar(static_cast<int>(id))->RequestRacerReaction(reaction, 0.0f, 1);
	PlayerEliminated(id, ::eFinishReason_Eliminated);
}

// after the warm-up the round timer shows and the rounds begin
void Race_GameTypeKnockout::UpdateWarmup(float)
{
	if (RaceHandler::m_RaceTime.m_fTime - m_roundStartTime > WarmupTime)
	{
		ShowRoundTimer();
		m_modeState = KnockoutModeState_Rounds;
		m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
	}
	HideMarkerIcon();
}

void Race_GameTypeKnockout::ModeUpdate(float dt)
{
	Race_GameTypeTrackBase::ModeUpdate(dt);
	if (m_gameOverSent != 0)
	{
		HideRoundTimer();
		return;
	}
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
	{
		HideRoundTimer();
		if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
		{
			return;
		}
	}
	if (m_ghostHitTimer > 0.0f)
	{
		m_ghostHitTimer = m_ghostHitTimer - dt;
	}
	UpdateLaps();
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker != 0)
		{
			marker->Disable(0xFFFFFFFF);
		}
	}
	switch (m_modeState)
	{
	case KnockoutModeState_Start:
		m_modeState = KnockoutModeState_Warmup;
		UpdateWarmup(dt);
		break;
	case KnockoutModeState_Warmup:
		UpdateWarmup(dt);
		break;
	case KnockoutModeState_Rounds:
		UpdateRoundTimer();
		UpdateRace(dt);
		break;
	}
}

void Race_GameTypeKnockout::DeloadResources()
{
	GameEffectParticleSystem* const effect = m_chaser.m_pEffect;
	if (effect != 0)
	{
		effect->Stop();
		m_chaser.m_pEffect = 0;
	}
	m_chaser.m_pIcon = static_cast<SeInstanceTransformNode*>(0);
}

void Race_GameTypeKnockout::ShowMarkerIcon(unsigned int racerIndex)
{
	static float rot = 0.0f;                                               // 0x00C4B494
	const int index = static_cast<int>(racerIndex);
	SeInstanceTransformNode* node = static_cast<SeInstanceTransformNode*>(m_pWarmupNode.Get());
	if (index == -1 || node == 0)
	{
		return;
	}
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	const float frame = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	Racer* const racer = RaceHandler::m_ppCar == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace ? 0 : RaceHandler::m_ppCar[index];
	const SlSimdMath::SlMatrix4& body = racer->GetPhysicsBody()->m_worldTransform;
	SlSimdMath::SlMatrix4 m;
	m.row[0] = body.row[0];
	m.row[1] = body.row[1];
	m.row[2] = body.row[2];
	const SlSimdMath::SlVec up(m.row[1]);
	(SlSimdMath::SlVec(body.row[3]) + up + up).Store(m.row[3]);
	const float bob = sinf(rot) * 0.5f;
	(bob * up + SlSimdMath::SlVec(m.row[3])).Store(m.row[3]);
	SlMatrix4_PreRotateY(&m, rot);
	rot += frame;
	node = static_cast<SeInstanceTransformNode*>(m_pWarmupNode.Get());
	SlSimdMath::SlMatrix4& out = node->m_local;
	// the scale matrix of (0.5, 0.5, 0.5, 1) times the marker matrix
	__declspec(align(16)) float scale[4];
	SlSimdMath::SlVec(0.5f, 0.5f, 0.5f, 1.0f).Store(scale);
	SlSimdMath::Multiply(SlSimdMath::SlMat(SlSimdMath::SlVec(scale[0], 0.0f, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, scale[1], 0.0f, 0.0f),
		SlSimdMath::SlVec(0.0f, 0.0f, scale[2], 0.0f), SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, scale[3])),
		m).Store(out);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
}

// The chaser (inlined in the only constructor): nothing to chase with yet, then the state's reset.
BackMarkerChaser::BackMarkerChaser()
{
	m_chaseState = 0;
	m_pEffect = 0;
	m_pIcon = static_cast<SeInstanceTransformNode*>(0);
	Init();
}

void BackMarkerChaser::Init()
{
	m_phaseB = 0.0f;
	m_phaseA = 0.0f;
	m_state = kChaserState_Idle;
	m_racer = -1;
	m_target = -1;
	const SlSimdMath::SlVec zero(0.0f, 0.0f, 0.0f, 0.0f);
	zero.Store(m_vectorA);
	zero.Store(m_vectorB);
	if (m_pEffect != 0 && *m_pEffect->GetSystem() != 0)
	{
		m_pEffect->Stop();
	}
	if (m_pIcon.Get() != 0)
	{
		m_pIcon.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
}

void BackMarkerChaser::MoveEffects()
{
	using namespace SlSimdMath;
	const SlVector4& position = m_vectorB;
	if (m_pIcon != 0)
	{
		SlMatrix4R frame;
		StoreIdentity(frame.AsMatrix4());
		Racer* const racer = RaceHandler::GetCar(m_racer);
		const SlVector4 ahead = SlVec(_mm_setr_ps(0.0f, 0.0f, 10.0f, 0.0f));
		const SlMatrix4& body = racer->GetPhysicsBody()->m_worldTransform;
		const SlVec at = SlVec(ahead);
		const SlVec d = ((SplatX(at) * body.row[0] + SplatY(at) * body.row[1]) + (SplatZ(at) * body.row[2] + body.row[3])) - position;
		const SlVec squared = d * d;
		SlVec x;
		SlVec z;
		if (Sum3(squared).X() > 0.001f)
		{
			// x = d x up, y = d x x, then all three normalised
			const SlVec across = Cross3(d, SlVec(frame.row[1]));
			const SlVec up = Cross3(d, across);
			const SlVector4 acrossInverse = InvLength(Dot3(across, across));
			const SlVec upInverse = InvLength(Dot3(up, up));
			const SlVec dInverse = InvLength(Sum3(squared));
			x = SplatX(SlSimdMath::SlVec(acrossInverse)) * across;
			(SplatX(upInverse) * up).Store(frame.row[1]);
			z = SplatX(dInverse) * d;
		}
		else
		{
			z = SlVec(frame.row[2]);
			x = SlVec(frame.row[0]);
		}
		SlVec(position).Store(frame.row[3]);
		frame.row[3].w = 1.0f;
		const SlMatN rows(x, SlVec(frame.row[1]), z, SlVec(frame.row[3]));
		SeInstanceTransformNode* const icon = m_pIcon.Get();
		SlMatN(TransformRows(SlVec(_mm_setr_ps(0.5f, 0.0f, 0.0f, 0.0f)), rows), TransformRows(SlVec(_mm_setr_ps(0.0f, 0.5f, 0.0f, 0.0f)), rows),
			TransformRows(SlVec(_mm_setr_ps(0.0f, 0.0f, 0.3f, 0.0f)), rows), rows.r3).Store(icon->m_local);
		icon->m_bLocalChanged = 1;
		icon->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_pIcon->m_initialMatrix, m_pIcon->m_local);
		}
	}
	GameEffectParticleSystem* const effect = m_pEffect;
	if (effect != 0 && *effect->GetSystem() != 0)
	{
		SlMatrix4R matrix;
		SlVec(cXAxis).Store(matrix.row[0]);
		SlVec(cYAxis).Store(matrix.row[1]);
		SlVec(cZAxis).Store(matrix.row[2]);
		SlVec(position).Store(matrix.row[3]);
		matrix.row[3].w = 1.0f;
		{
			SeInstanceTransformNode* const target = m_pEffect->GetSystem()->Get();
			SlSimdMath::CopyMatrix(target->m_local, matrix.AsMatrix4());
			target->m_bLocalChanged = 1;
			target->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
			}
		}
	}
}

void BackMarkerChaser::UpdateWaiting(float dt)
{
	SlSimdMath::SlVector4 target = GetWorldChaseOffset();
	Racer* const racer = RaceHandler::GetCar(m_racer);
	const SlSimdMath::SlVector4 velocity = racer->GetLinVelocity();
	const float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity))).X() + 20.0f;
	MoveToTarget(target, dt, speed);
	MoveEffects();
}

// The knock out mode's destructor: its two nodes are let go.

Race_GameTypeKnockout::~Race_GameTypeKnockout()
{
	m_pWarmupNode = static_cast<SeNodeBase*>(0);
}

Race_GameTypeKnockout::Race_GameTypeKnockout()
{
}

// a new event: round one, nobody out, the chaser idle and the warm-up again
void Race_GameTypeKnockout::ResetState()
{
	m_roundStartTime = RaceHandler::m_RaceTime.m_fTime;
	m_round = 0;
	WarmupTime = g_Race_GameTypeKnockout_warmupTime;
	for (unsigned int i = 0; i < kNumEliminatedSlots; ++i)
	{
		m_eliminated[i] = 0;
	}
	m_lastBackMarker = -1;
	m_BackMarkerTarget = -1;
	m_chaseDelay = 0.0f;
	m_modeState = KnockoutModeState_Start;
	m_chaser.m_phaseB = 0.0f;
	m_chaser.m_phaseA = 0.0f;
	m_chaser.m_state = kChaserState_Idle;
	m_chaser.m_racer = -1;
	m_chaser.m_target = -1;
	const SlSimdMath::SlVec zero(0.0f, 0.0f, 0.0f, 0.0f);
	zero.Store(m_chaser.m_vectorA);
	zero.Store(m_chaser.m_vectorB);
	if (m_chaser.m_pEffect != 0 && *m_chaser.m_pEffect->GetSystem() != 0)
	{
		m_chaser.m_pEffect->Stop();
	}
	if (m_chaser.m_pIcon.Get() != 0)
	{
		m_chaser.m_pIcon.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	m_ghostHitTimer = 0.0f;
	m_gameOverSent = 0;
	m_succeeded = 0;
	ResetGhostEffects();
	HideAllEliminatedSwipes();
}

void Race_GameTypeKnockout::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		Completed(racer);
		Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, ::eRaceModeEvent_GameWon, value, extra);
		break;
	case ::eRaceModeEvent_Eliminated:
		EliminateBackMarker(static_cast<unsigned int>(racer));
		break;
	case kModeEvent_ResetTimer:
		ResetTimer(static_cast<unsigned int>(racer));
		break;
	}
}

// The firework model as the icon (made once, under the track) is shown, and the firework trail, from
// the pool the first time, burns on under the scene root.
void BackMarkerChaser::StartEffects()
{
	if (m_pIcon.Get() == 0)
	{
		SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/weapons/scenes/firework_entity.mb:se_entity_root_firework.model").Get();
		if (definition != 0)
		{
			m_pIcon = SePtr<SeInstanceTransformNode >(static_cast<SeInstanceTransformNode*>(definition->Instance(0, static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get()), 1).Get()));
		}
	}
	if (m_pIcon.Get() != 0)
	{
		m_pIcon.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	if (m_pEffect == 0)
	{
		m_pEffect = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_FireworkTRAIL_01));
		if (m_pEffect != 0)
		{
			m_pEffect->Reparent(static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
			m_pEffect->Restart();
			m_pEffect->m_pRacer = 0;
			m_pEffect->SetDuration(1000.0f);
		}
	}
	if (m_pEffect != 0 && m_pEffect->GetSystem()->Get() != 0)
	{
		m_pEffect->Start(0.0f);
	}
}

void BackMarkerChaser::UpdateState(int, float dt)
{
	switch (m_state)
	{
	case kChaserState_Idle:
		if (m_target != -1)
		{
			m_racer = m_target;
			ResetChaserPosition(m_target);
			m_state = kChaserState_Start;
			m_target = -1;
		}
		break;
	case kChaserState_Stop:
		StopEffects(dt);
		break;
	case kChaserState_Start:
		m_state = kChaserState_Waiting;
		StartEffects();
		break;
	case kChaserState_Waiting:
		UpdateWaiting(dt);
		break;
	case kChaserState_Executing:
		UpdateExecuting(dt);
		break;
	}
}

// 0x00768710 folded on PC with Race_GameTypeVersus::EnableGameNodes
int Race_GameTypeKnockout::EnableGameNodes(unsigned int enable)
{
	return Race_GameTypeBase::EnableGameNodes(enable) != 0;
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeKnockout::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

void Race_GameTypeKnockout::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data == 0)
	{
		return;
	}
	const char* sheet = "Knockout_1_Tuning";
	const int event = GetWTEventId();
	if (event != -1)
	{
		sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
	}
	const unsigned int difficulty = static_cast<unsigned int>(GetWtEventDiff());
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	PopulateSetup(&excel, sheet, difficulty);
	ResetState();
}

void Race_GameTypeKnockout::Init()
{
	m_chaser.m_chaseState = 0;
	m_chaser.m_pEffect = 0;
	m_chaser.m_pIcon = static_cast<SeInstanceTransformNode*>(0);
	m_chaser.Init();
	m_chaser.m_pOwner = this;
	m_pWarmupNode = static_cast<SeNodeBase*>(0);
	ResetState();
}

void Race_GameTypeKnockout::Reset()
{
	Race_GameTypeBase::Reset();
	ResetState();
}

void Race_GameTypeKnockout::OnPostIntegrate(float dt)
{
	BackMarkerChaser& chaser = m_chaser;
	chaser.UpdateRacerChaseOffset(dt);
	chaser.UpdateState(m_chaser.m_state, dt);
	if (m_modeState == KnockoutModeState_Rounds)
	{
		ShowMarkerIcon(static_cast<unsigned int>(m_BackMarkerTarget));
	}
}
