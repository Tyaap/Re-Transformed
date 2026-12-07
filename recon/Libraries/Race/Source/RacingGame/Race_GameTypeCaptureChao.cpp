#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "ArenaObject.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/NetMessage_RaceModeComplex.h"
#include "RaceHandler.h"
#include "Race_GameTypeBase.h"
#include "Race_GameTypeCaptureChao.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "RacerMarkerService.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SmsMsgParam.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include <malloc.h>
#include <map>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GameStringHashes.h"

#include "GameEffectParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "SlowdownSeverity.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/GameManager.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Track.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "RacerNavMarker.h"
#include "Libraries/Race/Source/Inventory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/Race_GameTypeBattle.h"

#include "Libraries/Race/Source/RaceDirector.h"
#include "RacerLives.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SeCore/Common/SeClockManager.h"

#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	int __cdecl CompareChaoPositions(const void* left, const void* right);  // 0x0076DCE0 (defined after its user)

	const int kEvent_Drop = static_cast<int>(HASH_DropAnObject);
	const float kHitThrow = 40.0f;

	const unsigned int kNumPoints = 8;

	const unsigned int kSpawnRayFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200;
	const float kSpawnRayDrop = -2.5f;
	// the race mode events. Guessed: the names.
	enum eCaptureChaoEvent
	{
		kEvent_Spawn = 2,
		kEvent_Collect = 4,
		kEvent_Deposit = 0x10,
		kEvent_Respawn = 0x20,
		kEvent_RequestCollect = 0x40
	};
	const float kTimerWarning = 30.0f;

	// the floor ray: from the point lifted 1 m, 5 m down
	__declspec(align(16)) const float kFloorRayOffset[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
	__declspec(align(16)) const float kFloorRayDown[4] = { 0.0f, -5.0f, 0.0f, 0.0f };

	const float kMarkerSpin = 3.0f;

	const float kDropSpeedLow = 10.0f;
	const float kDropSpeedHigh = 30.0f;
	const unsigned int kSightRayFlags = 4;
	__declspec(align(16)) const float kDropRayDown[4] = { 0.0f, -50.0f, 0.0f, 0.0f };
	__declspec(align(16)) const float kDropRayLift[4] = { 0.0f, 3.0f, 0.0f, 0.0f };
	__declspec(align(16)) const float kNoOffset[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	const float kChaoSpinRate = 3.0f;
	const float kCarrierCantFireTime = 3.4028235e+37f;
	// marker icon hashes (their strings are not in the executable)
	const unsigned int kIcon_Deposit = 0xA08BEA37;
	const unsigned int kIcon_Chao = 0x3BBED5F5;

	// Race_GameTypeBase
	const unsigned int kNumBalloonSways = 5;
	const unsigned int kAllSways = 0xFFFFFFFF;

	const unsigned int kTextId_ChaoSpawnIn = 10;
	const float kMpsToMph = 2.2367573f;
	const float kLowTime = 30.0f;
	const float kMinCollectDistanceSquared = 22500.0f;  // 150 m

	// one row of the position sort
	struct ChaoPosition
	{
		int m_racer;
		unsigned int m_numChaos;
		float m_tieBreakA;
		float m_tieBreakB;
	};

	// The qsort callback (passed by UpdateCurrentPositions): most chaos
	// first; then (with chaos) the larger first tie break, (without) the larger second; then the lower racer index
	int __cdecl CompareChaoPositions(const void* left, const void* right)     // 0x0076DCE0
	{
		const ChaoPosition* const a = static_cast<const ChaoPosition*>(left);
		const ChaoPosition* const b = static_cast<const ChaoPosition*>(right);
		if (a->m_numChaos < b->m_numChaos)
		{
			return 1;
		}
		if (a->m_numChaos > b->m_numChaos)
		{
			return -1;
		}
		const float tieA = a->m_numChaos != 0 ? a->m_tieBreakA : a->m_tieBreakB;
		const float tieB = a->m_numChaos != 0 ? b->m_tieBreakA : b->m_tieBreakB;
		if (tieB > tieA)
		{
			return 1;
		}
		if (tieB < tieA)
		{
			return -1;
		}
		return a->m_racer >= b->m_racer ? 1 : -1;
	}
}

class Finisher;

// The saved tuning values of this file's setup classes (the XML names are the original strings).
//
// The generated classes have no member names for these
// values, so they are reached by offset (At); the XML names are the original strings.

static const char* CaptureChaoSounds = "CaptureTheChao.bnk";                 // 0x00B88AEC  "CaptureTheChao.bnk"
float g_Race_GameTypeCaptureChao_00B88BAC = 3.0f;                       // 0x00B88BAC  (3.0: a node radius)
float g_k_TEXT_DISPLAY_TIME = 2.0f;                                   // 0x00B88C28
unsigned int Race_GameTypeCaptureChao::m_Duration = 0xF0;              // 0x00B88C2C
unsigned int Race_GameTypeCaptureChao::m_ScoreLimit = 5;                 // 0x00B88C30
float Race_GameTypeCaptureChao::m_ChaoMarkerScale = 1.2f;                     // 0x00B88C34
float Race_GameTypeCaptureChao::m_SpawnDelay = 5.0f;                     // 0x00B88C38
float g_Race_GameTypeCaptureChao_00B88C3C = 15.0f;                    // 0x00B88C3C
float Race_GameTypeCaptureChao::m_ScoreLimitOverDelay = 3.0f;                     // 0x00B88C40
float Race_GameTypeCaptureChao::m_fBalloonHeight = 0.9f;                     // 0x00B88C44
float Race_GameTypeCaptureChao::m_fBalloonHeightOffset = 0.3f;                     // 0x00B88C48
float Race_GameTypeCaptureChao::m_fBalloonMarkerOffset = 1.5f;                     // 0x00B88C4C
float Race_GameTypeCaptureChao::m_fBalloonScale = 0.4f;                     // 0x00B88C50
float Race_GameTypeCaptureChao::m_fCarrierSpeedMul = 0.8f;                     // 0x00B88C54
float Race_GameTypeCaptureChao::m_fMinSpeedForSteal = 25.0f;                    // 0x00B88C58
float Race_GameTypeCaptureChao::m_fMaxDropDistance = 30.0f;                    // 0x00B88C5C
float Race_GameTypeCaptureChao::m_fMinDropDistance = 10.0f;                    // 0x00B88C60
float Race_GameTypeCaptureChao::m_fDropSpeed = 20.0f;                    // 0x00B88C64
float Race_GameTypeCaptureChao::m_fMinDropTime = 0.5f;                     // 0x00B88C68
float Race_GameTypeCaptureChao::m_fDropGravity = 30.0f;                    // 0x00B88C6C
float Race_GameTypeCaptureChao::m_fMinBalloonDistanceChange = 0.05f;                    // 0x00B88C70
float Race_GameTypeCaptureChao::m_fMaxBalloonDistanceChange = 0.15f;                    // 0x00B88C74
float Race_GameTypeCaptureChao::m_fMinBalloonSpeed = 0.05f;                    // 0x00B88C78
float Race_GameTypeCaptureChao::m_fMaxBalloonSpeed = 0.1f;                     // 0x00B88C7C
float Race_GameTypeCaptureChao::m_fBalloonAccel = 0.03f;                    // 0x00B88C80
float Race_GameTypeCaptureChao::m_fBalloonAngleMul = 1.5f;                     // 0x00B88C84
float Race_GameTypeCaptureChao::m_fBalloonVehicleAccel = 5.0f;                     // 0x00B88C88
float Race_GameTypeCaptureChao::m_fBalloonVehicleAccelSpeedMul = 2.5f;                     // 0x00B88C8C
float Race_GameTypeCaptureChao::m_fBalloonVehicleAccelMaxSpeed = 10.0f;                    // 0x00B88C90
float Race_GameTypeCaptureChao::m_fBalloonVehicleAccelMaxDistance = 0.3f;                     // 0x00B88C94
float Race_GameTypeCaptureChao::m_fSpinoutNoCollectTime = 1.75f;                    // 0x00B88C98
float Race_GameTypeCaptureChao::m_fUFOScale = 4.5f;                     // 0x00B88C9C
float Race_GameTypeCaptureChao::m_fUFOHeight = 4.5f;                     // 0x00B88CA0
float Race_GameTypeCaptureChao::m_fUFOMarkerOffset = 2.75f;    // 0x00B88CA4

unsigned int Race_GameTypeCaptureChao::m_bCarrierCantFire;                            // 0x00C4A320

// The capture-the-chao announcement hash lists: static std::map<unsigned int, unsigned int> objects (character
// name hash -> announcement hash) filled by the Populate functions below (static initialisers).

typedef std::map<unsigned int, unsigned int> HashToHashMap;

HashToHashMap g_ChaoScoredHashes;            // 0x00C4A368
HashToHashMap g_ChaoScoredHashes2;           // 0x00C4A378
HashToHashMap g_ChaoDroppedHashes;           // 0x00C4A388
HashToHashMap g_ChaoHasHashes;               // 0x00C4A398

void Race_GameTypeCaptureChao::UpdateCurrentPositions(RacePosition* positions)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	ChaoPosition* const rows = static_cast<ChaoPosition*>(_alloca(count * sizeof(ChaoPosition)));
	for (int i = 0; i < count; ++i)
	{
		const RacerStats* const stats = RaceHandler::GetCar(i)->m_pRacerStats;
		rows[i].m_racer = i;
		rows[i].m_numChaos = stats != 0 ? stats->m_numChaos : 0;
		rows[i].m_tieBreakA = m_tieBreakA[i];
		rows[i].m_tieBreakB = m_tieBreakB[i];
	}
	qsort(rows, count, sizeof(ChaoPosition), CompareChaoPositions);
	for (int i = 0; i < count; ++i)
	{
		const float place = static_cast<float>(i);
		positions[i].m_racer = rows[i].m_racer;
		positions[i].m_key = place;
		Racer* const racer = RaceHandler::GetCar(rows[i].m_racer);
		if (racer != 0 && racer->m_pRacerStats != 0)
		{
			racer->m_pRacerStats->m_position = static_cast<int>(place);
		}
	}
}

namespace
{
	// the squared distance of two points (name guessed): an inline function of two references returning float (CollectMessage)
	// kept: an inline of the original (see above)
	inline float DistanceSquared(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b)
	{
		return SlSimdMath::LengthSq3(SlSimdMath::SlVec(a) - SlSimdMath::SlVec(b)).X();
	}
}

HUD::HUDQueuedTextCallback::~HUDQueuedTextCallback()
{
}

void Race_GameTypeCaptureChao::TransferMessage(int from, int to)
{
	if (m_carrier == -1)
	{
		return;
	}
	Racer* const thief = to != -1 ? RaceHandler::GetCar(to) : 0;
	Racer* const carrier = from != -1 ? RaceHandler::GetCar(from) : 0;
	if (thief == 0 || carrier == 0)
	{
		return;
	}
	const float speed = thief->GetVehicleSpeedMps() * kMpsToMph;
	if (speed > m_fMinSpeedForSteal)
	{
		if (m_noCollectTime[to] == 0.0f &&
			(carrier->m_statusController.m_activeStatusMask & ::status_Shield) == 0)
		{
			NetMessage_RaceModeComplex* const message =
				Race_GameTypeBase::SendNetMessage_CreateComplex();
			message->SetChaoTransferred(from, to);
			Race_GameTypeBase::SendNetMessage_SendComplex(message);
		}
	}
	else
	{
		// too slow to steal it: no stealing for a moment
		m_noCollectTime[to] = m_fSpinoutNoCollectTime;
	}
}

void Race_GameTypeCaptureChao::UpdateGameOverCheck()
{
	if (m_chaoState == CaptureChaoState_GameOverDelay && m_chaoTimer <= 0.0f)
	{
		Race_GameTypeBase::SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions[0].m_racer, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

void Race_GameTypeCaptureChao::Completed(int)
{
	m_chaoState = CaptureChaoState_Complete;
	m_finished = 1;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(RaceHandler::m_pRacePositions[i].m_racer);
		if (racer != 0 && racer->m_pRacerStats != 0)
		{
			racer->m_pRacerStats->m_finishTime = static_cast<float>(i);
		}
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int racer = RaceHandler::m_pRacePositions[i].m_racer;
		SlDebugPrintfNoLevel("Adding Racer %u finisher. Completed().\n", racer);
		RaceHandler::AddFinisher(racer, ::eFinishReason_Finished);
	}
}

void Race_GameTypeCaptureChao::UpdateHud(float)
{
	const float timeLeft = m_time;
	bool warn = false;
	if (timeLeft < kLowTime && m_warnTimeLow != 0)
	{
		warn = true;
		m_warnTimeLow = 0;
	}
	const int leader = RaceHandler::m_pRacePositions[0].m_racer;
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		if (m_refreshHUD != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CHAO_SHOW, racer->m_view, 0, 0);
		}
		if (warn)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
		}
		if (timeLeft < kLowTime)
		{
			// (seconds left, the mode's duration, 0, display style 2)
			const HUD::MsgParam timer[4] = { HUD::MsgParam(timeLeft + 0.99f), HUD::MsgParam(static_cast<float>(m_Duration)), HUD::MsgParam(0), HUD::MsgParam(HUD::TimerFormat_Floor) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view,
				timer, 4);
		}
		const HUD::MsgParam scores[3] = { HUD::MsgParam(racer->m_index), HUD::MsgParam(leader), HUD::MsgParam(leader) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CHAO_SET_IDS, racer->m_view,
			scores, 3);
	}
	m_refreshHUD = 0;
}

void Race_GameTypeCaptureChao::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessGap(parent, "GameMode", flags);
		SlXML::AccessU32(parent, "Duration", &Race_GameTypeCaptureChao::m_Duration, flags, 0, 480);
		SlXML::AccessU32(parent, "ScoreLimit", &Race_GameTypeCaptureChao::m_ScoreLimit, flags, 0, 20);
		SlXML::AccessBool(parent, "CarrierCantFire", &Race_GameTypeCaptureChao::m_bCarrierCantFire, flags);
		SlXML::AccessF32(parent, "CarrierSpeedMul", &Race_GameTypeCaptureChao::m_fCarrierSpeedMul, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(parent, "Spawn_Delay", &Race_GameTypeCaptureChao::m_SpawnDelay, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "MaxTimeOnFloor", &g_Race_GameTypeCaptureChao_00B88C3C, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "ScoreLimitOverDelay", &Race_GameTypeCaptureChao::m_ScoreLimitOverDelay, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "SpinoutNoCollectTime", &Race_GameTypeCaptureChao::m_fSpinoutNoCollectTime, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "MinSpeedForSteal", &Race_GameTypeCaptureChao::m_fMinSpeedForSteal, flags, 0.0f, 100.0f, 1.0f);
		SlXML::AccessF32(parent, "ChaoMarkerScale", &Race_GameTypeCaptureChao::m_ChaoMarkerScale, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessGap(parent, "UFO", flags);
		SlXML::AccessF32(parent, "UFOScale", &Race_GameTypeCaptureChao::m_fUFOScale, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "UFOHeight", &Race_GameTypeCaptureChao::m_fUFOHeight, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "UFOMarkerOffset", &Race_GameTypeCaptureChao::m_fUFOMarkerOffset, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessGap(parent, "DropChao", flags);
		SlXML::AccessF32(parent, "MaxDropDistance", &Race_GameTypeCaptureChao::m_fMaxDropDistance, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "MinDropDistance", &Race_GameTypeCaptureChao::m_fMinDropDistance, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "DropSpeed", &Race_GameTypeCaptureChao::m_fDropSpeed, flags, 0.0f, 100.0f, 1.0f);
		SlXML::AccessF32(parent, "MinDropTime", &Race_GameTypeCaptureChao::m_fMinDropTime, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "DropGravity", &Race_GameTypeCaptureChao::m_fDropGravity, flags, 9.8f, 100.0f, 0.1f);
		SlXML::AccessGap(parent, "Balloon", flags);
		SlXML::AccessF32(parent, "BalloonHeight", &Race_GameTypeCaptureChao::m_fBalloonHeight, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(parent, "BalloonHeightOffset", &Race_GameTypeCaptureChao::m_fBalloonHeightOffset, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(parent, "BalloonScale", &Race_GameTypeCaptureChao::m_fBalloonScale, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(parent, "BalloonMarkerOffset", &Race_GameTypeCaptureChao::m_fBalloonMarkerOffset, flags, 0.0f, 5.0f, 0.1f);
		SlXML::AccessGap(parent, "BalloonSway", flags);
		SlXML::AccessF32(parent, "MinBalloonDistanceChange", &Race_GameTypeCaptureChao::m_fMinBalloonDistanceChange, flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(parent, "MaxBalloonDistanceChange", &Race_GameTypeCaptureChao::m_fMaxBalloonDistanceChange, flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(parent, "MinBalloonSpeed", &Race_GameTypeCaptureChao::m_fMinBalloonSpeed, flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(parent, "MaxBalloonSpeed", &Race_GameTypeCaptureChao::m_fMaxBalloonSpeed, flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(parent, "BalloonAccel", &Race_GameTypeCaptureChao::m_fBalloonAccel, flags, 0.0f, 1.0f, 0.001f);
		SlXML::AccessF32(parent, "BalloonAngleMul", &Race_GameTypeCaptureChao::m_fBalloonAngleMul, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessGap(parent, "BalloonAccelSway", flags);
		SlXML::AccessF32(parent, "m_fBalloonVehicleAccel", &Race_GameTypeCaptureChao::m_fBalloonVehicleAccel, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessF32(parent, "m_fBalloonVehicleAccelSpeedMul", &Race_GameTypeCaptureChao::m_fBalloonVehicleAccelSpeedMul, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessF32(parent, "m_fBalloonVehicleAccelMaxSpeed", &Race_GameTypeCaptureChao::m_fBalloonVehicleAccelMaxSpeed, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessF32(parent, "m_fBalloonVehicleAccelMaxDistance", &Race_GameTypeCaptureChao::m_fBalloonVehicleAccelMaxDistance, flags, 0.0f, 10.0f, 0.001f);
	}
}

void Race_GameTypeCaptureChao::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	if (flags != 0)
	{
		SerialiseModeXmlSheet(SlXML::AccessAttribute(parent, "CaptureTheChao", flags, 1), flags);
	}
}

int Race_GameTypeCaptureChao::GetNumChaos(int index)
{
	const Racer* const racer = RaceHandler::GetCar(index);
	if (racer != 0 && racer->m_pRacerStats != 0)
	{
		return racer->m_pRacerStats->m_numChaos;
	}
	return 0;
}

void Race_GameTypeCaptureChao::OnCustomForceFinish()
{
	Completed(0);
}

// the spawn count-down text (the HUD's queued text calls back with id 10)
void Race_GameTypeCaptureChao::OnShow(float& time, CSizedStringGen& text, unsigned int id)
{
	if (id != kTextId_ChaoSpawnIn)
	{
		return;
	}
	const char* format =
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
		->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_SPAWN_IN"));
	const float timer = m_chaoTimer;
	const float seconds = !(3.0f < timer) ? timer : 3.0f;
	if (format == 0)
	{
		format = "%i";
	}
	sprintf_s(text.m_pBuffer, text.m_uSize, format, static_cast<int>(static_cast<float>(floor(seconds + 0.99f))));
	time = m_chaoTimer;
}

void Race_GameTypeCaptureChao::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	if (first == 0 || second == 0)
	{
		return;
	}
	const int firstId = first->m_index;
	const int secondId = second->m_index;
	if (firstId == m_carrier)
	{
		TransferMessage(firstId, secondId);
	}
	else if (secondId == m_carrier)
	{
		TransferMessage(secondId, firstId);
	}
}

// a ray (offset + from, along dir) against the world, ignoring the racer's own body; on a hit the
// point of the first result (the binary always copies result 0's point, whichever result hit)
int Race_GameTypeCaptureChao::InternalRayCast(Racer* racer, SlSimdMath::SlVector4* hit, const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& dir, unsigned int flags, const SlSimdMath::SlVector4& offset)
{
	SlSimdMath::SlVector4 start;
	(SlSimdMath::SlVec(offset) + SlSimdMath::SlVec(from)).Store(start);
	m_ray.RayCast(start, dir, CollisionTypes_World, racer->GetPhysicsBody(), 0, 0.0f, flags);
	const unsigned int count = m_ray.m_numHits;
	const SlCollisionRayCastResult* const results = m_ray.m_pResults;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (results[i].m_hit != 0)
		{
			*hit = results[0].m_point;
			return 1;
		}
	}
	return 0;
}

void Race_GameTypeCaptureChao::DestroyEntities()
{
	SeGraphNode* const chao = static_cast<SeGraphNode*>(m_chaoNode.Get());
	if (chao != 0)
	{
		chao->RemoveFromGraph(1);
	}
	m_chaoNode = 0;
	m_chaoArena.Destroy();
	m_groundArena.Destroy();
	m_ufoArena.Destroy();
	m_spawnEffect.Destroy();
	m_despawnEffect.Destroy();
	m_pickupEffect.Destroy();
	m_dropEffect.Destroy();
	m_scoreEffect.Destroy();
	m_targetZoneEffect.Destroy();
	m_glowZoneEffect.Destroy();
}

void Race_GameTypeCaptureChao::Init()
{
	for (unsigned int i = 0; i < kNumPoints; ++i)
	{
		if (m_spawnPoints[i] != 0)
		{
			SeNodeRelease::Release(m_spawnPoints[i]);
		}
	}
	for (unsigned int i = 0; i < kNumPoints; ++i)
	{
		if (m_depositPoints[i] != 0)
		{
			SeNodeRelease::Release(m_depositPoints[i]);
		}
	}
	Reset();
}

void Race_GameTypeCaptureChao::SetNewBalloonSpeed(Racer* racer, unsigned int reset, unsigned int sway)
{
	if (reset != 0)
	{
		for (unsigned int i = 0; i < kNumBalloonSways; ++i)
		{
			m_swayAngle[i] = 0.0f;
			m_swaySpeed[i] = 0.0f;
			m_swayTargetSpeed[i] =
				RandGame.genrand_f32(m_fMinBalloonSpeed, m_fMaxBalloonSpeed);
			m_swayLimit[i] =
				RandGame.genrand_f32(m_fMinBalloonDistanceChange, m_fMaxBalloonDistanceChange);
		}
		const SlSimdMath::SlVector4 velocity = racer != 0 ? racer->GetLinVelocity() : g_SlVector4_Zero;
		m_balloonVelocity = velocity;
		m_balloonOffset = g_SlVector4_Zero;
		m_balloonOffsetVelocity = g_SlVector4_Zero;
		return;
	}
	// swing the chosen sway (or all of them) back the other way at a new speed
	for (unsigned int i = 0; i < kNumBalloonSways; ++i)
	{
		if (sway != kAllSways && sway != i)
		{
			continue;
		}
		const float direction = m_swayTargetSpeed[i] < 0.0f ? -1.0f : 1.0f;
		m_swayTargetSpeed[i] =
			-direction * RandGame.genrand_f32(m_fMinBalloonSpeed, m_fMaxBalloonSpeed);
		m_swayLimit[i] =
			RandGame.genrand_f32(m_fMinBalloonDistanceChange, m_fMaxBalloonDistanceChange);
	}
}

void Race_GameTypeCaptureChao::SpawnMessage()
{
	unsigned int spawn = static_cast<unsigned char>(static_cast<unsigned char>(RandGame.genrand_u32()) % static_cast<unsigned char>(m_numSpawnPoints));
	if (m_deposit != -1)
	{
		// keep away from the deposit point in use
		unsigned int count = m_numSpawnPoints;
		int* const candidates = static_cast<int*>(_alloca(count * sizeof(int)));
		for (unsigned int i = 0; i < count; ++i)
		{
			candidates[i] = i;
		}
		const float limit = g_Race_GameTypeCaptureChao_00B88BAC + 2.0f;
		const float limitSquared = limit * limit;
		unsigned int i = 0;
		while (i < count)
		{
			const float distance = DistanceSquared(static_cast<SeInstanceTransformNode*>(m_depositPoints[m_deposit].Get())->m_world.row[3], static_cast<SeInstanceTransformNode*>(m_spawnPoints[candidates[i]].Get())->m_world.row[3]);
			if (distance < limitSquared)
			{
				for (unsigned int j = i; j < count - 1; ++j)
				{
					candidates[j] = candidates[j + 1];
				}
				--count;
			}
			else
			{
				++i;
			}
			if (count != 0)
			{
				spawn = candidates[static_cast<unsigned char>(static_cast<unsigned char>(RandGame.genrand_u32()) % static_cast<unsigned char>(count))];
			}
		}
	}
	Race_GameTypeBase::SendNetMessage_RaceModeEvent(0, kEvent_Spawn, spawn, 0);
	const float sinceSpawn = m_timeSinceSpawn;
	m_timeSinceSpawn = sinceSpawn < 0.0f ? sinceSpawn : 0.0f;
}

void Race_GameTypeCaptureChao::CollectMessage(int racerIndex)
{
	int deposit = m_deposit;
	if (deposit == -1)
	{
		deposit = static_cast<unsigned char>(static_cast<unsigned char>(RandGame.genrand_u32()) % static_cast<unsigned char>(m_numDepositPoints));
		Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (racer != 0)
		{
			// pick a deposit point at least 150 m away from the collector
			unsigned int count = m_numDepositPoints;
			int* const candidates = static_cast<int*>(_alloca(count * sizeof(int)));
			for (unsigned int i = 0; i < count; ++i)
			{
				candidates[i] = i;
			}
			unsigned int i = 0;
			while (i < count)
			{
				if (DistanceSquared(racer->GetPhysPosition(), static_cast<SeInstanceTransformNode*>(m_depositPoints[candidates[i]].Get())->m_world.row[3]) <
					kMinCollectDistanceSquared)
				{
					for (unsigned int j = i; j < count - 1; ++j)
					{
						candidates[j] = candidates[j + 1];
					}
					--count;
				}
				else
				{
					++i;
				}
			}
			if (count != 0)
			{
				deposit = candidates[static_cast<unsigned char>(static_cast<unsigned char>(RandGame.genrand_u32()) % static_cast<unsigned char>(count))];
			}
		}
	}
	Race_GameTypeBase::SendNetMessage_RaceModeEvent(racerIndex, kEvent_RequestCollect, deposit, 0);
}

void Race_GameTypeCaptureChao::FindGoodDropPosition(SlSimdMath::SlVector4& out, const SlSimdMath::SlVector4& direction, int racerIndex, int& failed)
{
	using namespace SlSimdMath;
	failed = 0;
	SlVec(g_SlVector4_Zero).Store(out);
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0)
	{
		return;
	}
	SlVector4 position = SlVec(racer->GetPhysPosition());
	out = position;
	if (racer->m_driveMode != ::eDriveMode_Car)
	{
		return;
	}
	// the direction without its vertical part
	const SlVec d = SlVec(direction);
	const SlVec level = d - Dot3Splat(d, SlVec(g_SlVector4_YAxis)) * SlVec(g_SlVector4_YAxis);
	const SlVec inverse = SplatX(InvLength(Dot3(level, level)));
	SlVector4 flat = inverse * level;
	const float speed = (Dot3(level, level) * inverse).X();
	const float blend = SlUnitRatio(speed, kDropSpeedLow, kDropSpeedHigh);
	const float distance = (1.0f - blend) * m_fMinDropDistance + m_fMaxDropDistance * blend;
	(SlVec::Splat(distance) * SlVec(flat) + SlVec(position)).Store(out);
	static const SlVector4 k_RAY_DIR = SlVec(kDropRayDown);     // 0x00C4A420
	static const SlVector4 k_RAY_OFFSET = SlVec(kDropRayLift);     // 0x00C4A410
	const unsigned int materials = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer);
	if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
	{
		position = SlVec(_mm_set_ss(distance * 0.5f));
		(SlVec(racer->GetPhysPosition()) + SplatX(SlVec(position)) * SlVec(flat)).Store(out);
		if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
		{
			position = SlVec(_mm_set_ss(-distance));
			(SlVec(racer->GetPhysPosition()) + SplatX(SlVec(position)) * SlVec(flat)).Store(out);
			if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
			{
				position = SlVec(_mm_set_ss(-distance * 0.5f));
				(SlVec(racer->GetPhysPosition()) + SplatX(SlVec(position)) * SlVec(flat)).Store(out);
				if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
				{
					out = racer->GetPhysPosition();
					if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
					{
						failed = 1;
						return;
					}
				}
			}
		}
	}
	if (failed != 0)
	{
		return;
	}
	// can the racer see the point?
	flat = SlVec(out) - SlVec(racer->GetPhysPosition());
	position = SlVec(kNoOffset);
	SlVector4 blocked;
	if (InternalRayCast(racer, &blocked, racer->GetPhysPosition(), flat, kSightRayFlags, position) != 0)
	{
		out = racer->GetPhysPosition();
		if (InternalRayCast(racer, &out, out, k_RAY_DIR, materials, k_RAY_OFFSET) == 0)
		{
			failed = 1;
		}
	}
}

void Race_GameTypeCaptureChao::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(CaptureChaoSounds),
		::eResourceType_SoundBank, false);
}

void Race_GameTypeCaptureChao::DoModeTutorial()
{
	Race_GameTypeBase::ShowModeInitialTutorial(TUTORIAL_CAPTURE_THE_CHAO_101);
}

void Race_GameTypeCaptureChao::ModeUpdate(float dt)
{
	if (static_cast<char>(m_runState) != kGameTypeState_Running)
	{
		return;
	}
	switch (m_chaoState)
	{
	case CaptureChaoState_CountDown:
	{
		const float before = m_chaoTimer;
		if (m_chaoTimer > 0.0f)
		{
			m_chaoTimer = m_chaoTimer - dt;
			if (m_chaoTimer <= 0.0f)
			{
				m_chaoState = CaptureChaoState_Spawn;
			}
		}
		if (m_showCountDown != 0 && m_chaoTimer < 4.0f)
		{
			m_showCountDown = 0;
			const char* format =
				GetSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_SPAWN_IN"));
			if (format == 0)
			{
				format = "%i";
			}
			char text[256];
			sprintf_s(text, sizeof(text), format,
				static_cast<int>(static_cast<float>(floor(m_chaoTimer + 0.99f))));
			Race_GameTypeBase::ShowGlobalText(text, m_chaoTimer,
				static_cast<HUD::HUDQueuedTextCallback*>(this),
				kTextId_ChaoSpawnIn);
		}
		const float after = m_chaoTimer;
		if ((before >= 3.0f && after < 3.0f) || (before >= 2.0f && after < 2.0f) || (before >= 1.0f && after < 1.0f))
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Count", 0, 0);
		}
		break;
	}
	case CaptureChaoState_Spawn:
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SpawnMessage();
		}
		break;
	case CaptureChaoState_OnFloor:
		m_floorTime = dt + m_floorTime;
		if ((!Network_IsNetworkGame() || Network_AmIHost()) &&
			g_Race_GameTypeCaptureChao_00B88C3C < m_floorTime)
		{
			SpawnMessage();
			m_floorTime = 0.0f;
		}
		break;
	case CaptureChaoState_GameOverDelay:
		if (m_chaoTimer >= 0.0f)
		{
			m_chaoTimer = m_chaoTimer - dt;
			if (m_chaoTimer < 0.0f)
			{
				m_chaoTimer = 0.0f;
			}
		}
		break;
	default:
		break;
	}
	const int count = RaceHandler::m_iNumActiveRacers;
	if (m_resetAllStar != 0)
	{
		for (int i = 0; i < count; ++i)
		{
			RacerMarkers::RacerMarkerService* const markers =
				static_cast<RacerMarkers::RacerMarkerService*>(RaceHandler::GetCar(i)->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
			if (markers != 0)
			{
				markers->m_suppressed = 1;
			}
		}
		m_resetAllStar = 0;
	}
	if ((m_chaoState == CaptureChaoState_OnFloor || m_chaoState == CaptureChaoState_Dropping) &&
		m_timeSinceSpawn >= 0.0f)
	{
		m_timeSinceSpawn = m_timeSinceSpawn + dt;
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		UpdateHud(dt);
	}
}

void Race_GameTypeCaptureChao::UpdateChaoDestination(float dt)
{
	using namespace SlSimdMath;
	ArenaObject& marker = m_ufoArena;
	if (marker.GetNode().Get() == 0)
	{
		return;
	}
	if (m_deposit == -1)
	{
		const SePtr<SeNodeBase > node = marker.GetNode();
		node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		return;
	}
	{
		const SePtr<SeNodeBase > node = marker.GetNode();
		node.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	SlMatrix4R matrix;
	const SlMatrix4& deposit = static_cast<SeInstanceTransformNode*>(m_depositPoints[m_deposit].Get())->m_world;
	float angle = dt * kMarkerSpin + m_markerAngle;
	CopyMatrix(matrix.AsMatrix4(), deposit);
	m_markerAngle = angle;
	if (angle > kTwoPi)
	{
		m_markerAngle = angle - kTwoPi;
	}
	SlMatrix4_PreRotateY(&matrix.AsMatrix4(), m_markerAngle);
	marker.OverridePhantomMatrix(&matrix.AsMatrix4());
	(SlVec::Splat(m_fUFOHeight) * SlVec(matrix.row[1]) + SlVec(matrix.row[3])).Store(matrix.row[3]);
	const __m128 scale = _mm_load_ss(&Race_GameTypeCaptureChao::m_fUFOScale);
	(SplatX(SlVec(_mm_move_ss(_mm_setzero_ps(), scale))) * SlVec(matrix.row[0])).Store(matrix.row[0]);
	(SplatX(SlVec(_mm_move_ss(_mm_setzero_ps(), scale))) * SlVec(matrix.row[1])).Store(matrix.row[1]);
	(SplatX(SlVec(_mm_move_ss(_mm_setzero_ps(), scale))) * SlVec(matrix.row[2])).Store(matrix.row[2]);
	{
		const SePtr<SeNodeBase > node = marker.GetNode();
		SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
		SlSimdMath::CopyMatrix(transform->m_local, matrix.AsMatrix4());
		transform->m_bLocalChanged = 1;
		transform->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(transform->m_initialMatrix, transform->m_local);
		}
	}
	{
		const SePtr<SeNodeBase > node = marker.GetNode();
		CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_world, matrix.AsMatrix4());
		static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
	}
}

void Race_GameTypeCaptureChao::DropMessage(int racerIndex, const SlSimdMath::SlVector4& direction, unsigned int forced)
{
	if (m_carrier == -1)
	{
		return;
	}
	int noPlace = 1;
	SlSimdMath::SlVector4 position;
	if (forced == 0 && (FindGoodDropPosition(position, direction, racerIndex, noPlace), noPlace == 0))
	{
		const int carrier = m_carrier;
		Racer* const racer = (RaceHandler::m_ppCar == 0 || carrier < 0 || RaceHandler::m_iNumCarsInRace <= carrier) ? 0 : RaceHandler::m_ppCar[carrier];
		const SlSimdMath::SlVector4& from = racer->GetPhysPosition();
		float time = m_fMinDropTime;
		if (m_fDropSpeed != 0.0f)
		{
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(position) - SlSimdMath::SlVec(from);
			time = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X() / m_fDropSpeed;
		}
		if (time < m_fMinDropTime)
		{
			time = m_fMinDropTime;
		}
		NetMessage_RaceModeComplex* const message = Race_GameTypeBase::SendNetMessage_CreateComplex();
		message->SetChaoDropped(position, time, racerIndex);
		Race_GameTypeBase::SendNetMessage_SendComplex(message);
		return;
	}
	SpawnMessage();
}

void Race_GameTypeCaptureChao::SetChaoOnFloor(const SlSimdMath::SlVector4& point, bool dropped)
{
	using namespace SlSimdMath;
	m_chaoTimer = 0.0f;
	m_floorTime = 0.0f;
	ArenaObject& chao = m_groundArena;
	m_carrier = -1;
	m_chaoState = dropped ? CaptureChaoState_Dropping : CaptureChaoState_OnFloor;
	if (chao.GetNode().Get() != 0)
	{
		const SlVector4 from = SlVec(point) + SlVec(kFloorRayOffset);
		SlVector4 up = SlVec(g_SlVector4_YAxis);
		const SlVector4 down = SlVec(kFloorRayDown);
		if (m_ray.RayCast(from, down, CollisionTypes_World, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			up = SlVec(m_ray.m_pResults[0].m_normal);
		}
		SlVec heading;
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			heading = SlVec(static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[2]);
		}
		// the rows: across (up x heading), up, along (across x up), the point
		const SlVec across = Normalise3(Cross3(SlVec(up), heading));
		const SlVec normal = Normalise3(SlVec(up));
		const SlVec along = Cross3(across, normal);
		const SlVec upright = Cross3(along, across);
		SlMatrix4R matrix;
		across.Store(matrix.row[0]);
		upright.Store(matrix.row[1]);
		along.Store(matrix.row[2]);
		SlVec(point).Store(matrix.row[3]);
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			SeInstanceTransformNode* const instance = static_cast<SeInstanceTransformNode*>(node.Get());
			CopyMatrix(instance->m_local, matrix.AsMatrix4());
			instance->m_bLocalChanged = 1;
			instance->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				CopyMatrix(instance->m_initialMatrix, instance->m_local);
			}
		}
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			SeInstanceTransformNode* const instance = static_cast<SeInstanceTransformNode*>(node.Get());
			CopyMatrix(instance->m_world, matrix.AsMatrix4());
			instance->SignalDirty();
		}
		GameEffectParticleSystem& land = m_dropEffect;
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			land.SetParticleSystemWorldTransform(static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3], 0);
		}
		land.Start(0.0f);
		land.Restart();
	}
	RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Spawn"), 0, 0);
	GameEffectParticleSystem& glow = m_glowZoneEffect;
	glow.Start(0.0f);
	glow.SetParticleSystemWorldTransform(point, 0);
	GameEffectParticleSystem& ring = m_spawnEffect;
	ring.Start(0.0f);
	ring.Restart();
	ring.SetParticleSystemWorldTransform(point, 0);
	if (chao.GetNode().Get() != 0)
	{
		chao.SetCollisionEnabled(1);
	}
}

// the chao goes back to a spawn point when its carrier is respotted
void Race_GameTypeCaptureChao::OnNetMessage_Respot(Racer* racer)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	if (racer->m_index == m_carrier && m_carrier != -1)
	{
		SpawnMessage();
	}
}

// the entities, the ray (out of the collision world), the effects, the chao's node, the arena objects and the
// spawn and deposit points go; the HUD callback base gets its own vtable back
Race_GameTypeCaptureChao::~Race_GameTypeCaptureChao()
{
	DestroyEntities();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

unsigned int Race_GameTypeCaptureChao::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maximum, unsigned int flags)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maximum, flags);
	if (items == 0)
	{
		return count;
	}
	if (count < maximum && m_groundArena.GetNode().Get() != 0 && (m_groundArena.GetNode().Get()->m_nodeFlags & SeNodeBaseFlag_Enabled) != 0)
	{
		HUD::Minimap_Item& item = items[count];
		item.m_shown = 1;
		const SePtr<SeNodeBase > node = m_groundArena.GetNode();
		item.m_position = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
		++count;
	}
	if (count < maximum && m_ufoArena.GetNode().Get() != 0 && (m_ufoArena.GetNode().Get()->m_nodeFlags & SeNodeBaseFlag_Enabled) != 0)
	{
		HUD::Minimap_Item& item = items[count];
		item.m_shown = 1;
		const SePtr<SeNodeBase > node = m_ufoArena.GetNode();
		item.m_position = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
		++count;
	}
	return count;
}

void Race_GameTypeCaptureChao::CreateEntities()
{
	DestroyEntities();
	SeDefinitionNode* const groundDefinition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/chao_ground_entity.mb:se_entity_chao_ground.model").Get();
	SeDefinitionNode* const chaoDefinition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/chao_entity.mb:se_entity_chao.model").Get();
	SeDefinitionNode* const stringDefinition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/chao_entity.mb:se_entity_chaostring.model").Get();
	SeDefinitionNode* const ufoDefinition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/weapons/scenes/ufo_entity.mb:se_entity_root_ufo_01.model").Get();
	SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	if (root != 0)
	{
		if (groundDefinition != 0)
		{
			const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(groundDefinition->Instance(0, root, 1).Get()));
			if (entity.Get() != 0)
			{
				SlSimdMath::SlVector4 position;
				SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
				m_groundArena.Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
			}
		}
		if (chaoDefinition != 0)
		{
			const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(chaoDefinition->Instance(0, root, 1).Get()));
			if (entity.Get() != 0)
			{
				SlSimdMath::SlVector4 position;
				SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
				m_chaoArena.Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
			}
		}
		if (stringDefinition != 0)
		{
			m_chaoNode = SePtr<SeNodeBase >(stringDefinition->Instance(0, root, 1).Get());
			if (m_chaoNode.Get() != 0)
			{
				static_cast<SeInstanceTransformNode*>(m_chaoNode.Get())->m_bInheritTransforms = 0;
				{
					SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(m_chaoNode.Get());
					SlSimdMath::CopyMatrix(target->m_local, g_SlMatrix4_Identity);
					target->m_bLocalChanged = 1;
					target->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
					}
				}
				SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_chaoNode.Get());
				SlSimdMath::CopyMatrix(node->m_world, g_SlMatrix4_Identity);
				node->SignalDirty();
			}
		}
		if (ufoDefinition != 0)
		{
			const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(ufoDefinition->Instance(0, root, 1).Get()));
			if (entity.Get() != 0)
			{
				SlSimdMath::SlVector4 position;
				SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
				m_ufoArena.Create(this, entity, position, 0, ArenaObject::kType_Pickup, 0);
			}
		}
	}
	m_groundArena.CreateCollision(g_Race_GameTypeCaptureChao_00B88BAC);
	m_ufoArena.CreateCollision(g_Race_GameTypeCaptureChao_00B88BAC);

	SeInstanceNode* const parent = static_cast<SeInstanceNode*>(RaceHandler::m_pTrack->m_pRoot.Get());
	GameEffectParticleSystem* effect = &m_targetZoneEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_TARGETZONE", 0, 1);
	effect->Reparent(parent);
	effect->SetColourModifier(effect->GetSystem()->Get(), 0.2f, 1.0f, 0.0f, 1.0f, -1);
	effect->Stop();
	effect = &m_glowZoneEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_GLOWZONE", 0, 1);
	effect->Reparent(parent);
	effect->SetColourModifier(effect->GetSystem()->Get(), 1.0f, 0.5f, 0.0f, 1.0f, -1);
	effect->Stop();
	effect = &m_spawnEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_SPAWN_01", 0, 1);
	effect->Reparent(parent);
	effect->Stop();
	effect = &m_despawnEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_DESPAWN_01", 0, 1);
	effect->Reparent(parent);
	effect->Stop();
	effect = &m_pickupEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_PICKUP_01", 0, 1);
	effect->Reparent(parent);
	effect->Stop();
	effect = &m_dropEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_DROP_01", 0, 1);
	effect->Reparent(parent);
	effect->Stop();
	effect = &m_scoreEffect;
	effect->OnInstance(0, "SeDefinitionParticleSystem_CHAO_SCORE_01", 0, 1);
	effect->Reparent(parent);
	effect->Stop();
}

int Race_GameTypeCaptureChao::EnableGameNodes(unsigned int enable)
{
	Race_GameTypeArenaBase::EnableGameNodes(enable);
	if (enable == 0)
	{
		return 1;
	}
	Se_TPointerArray<SeManagedNode > found;
	m_numSpawnPoints = 0;
	m_numDepositPoints = 0;
	SeLocatorManager* const locators = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
	if (locators != 0)
	{
		char tag[0x104];
		for (unsigned int i = 1; i <= kNumPoints; ++i)
		{
			sprintf_s(tag, 0x100, "Chao_spawn%i", i);
			if (locators->FindInstancesByTag(tag, found) != 0)
			{
				const SePtr<SeNodeBase > node(found[0]);
				m_spawnPoints[m_numSpawnPoints++] = node;
			}
		}
		for (unsigned int i = 1; i <= kNumPoints; ++i)
		{
			sprintf_s(tag, 0x100, "Chao_goal%i", i);
			if (locators->FindInstancesByTag(tag, found) != 0)
			{
				const SePtr<SeNodeBase > node(found[0]);
				m_depositPoints[m_numDepositPoints++] = node;
				continue;
			}
			sprintf_s(tag, 0x100, "Chao_goal_spawn%i", i);
			if (locators->FindInstancesByTag(tag, found) != 0)
			{
				const SePtr<SeNodeBase > node(found[0]);
				m_depositPoints[m_numDepositPoints++] = node;
			}
		}
	}
	CreateEntities();
	return 1;
}

void Race_GameTypeCaptureChao::Reset()
{
	SetNewBalloonSpeed(0, 1, kAllSways);
	m_timeSinceSpawn = -1.0f;
	m_showCountDown = 1;
	m_chaoState = CaptureChaoState_CountDown;
	m_markerAngle = 0.0f;
	m_chaoTimer = m_SpawnDelay;
	m_carrier = -1;
	m_deposit = -1;
	m_floorTime = 0.0f;
	m_dropRacer = -1;
	m_spawnIndex = -1;
	m_interestedInVehicularCollision = 1;
	m_resetAllStar = 1;
	m_finished = 0;
	m_refreshHUD = 1;
	m_warnTimeLow = 1;
	if (m_groundArena.GetNode().Get() != 0)
	{
		m_groundArena.SetCollisionEnabled(0);
	}
	InitialiseTimer(static_cast<float>(m_Duration), 0.0f, 1, 1, kTimerWarning);
	m_noCollectTime[0] = 0.0f;
	for (unsigned int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		m_tieBreakA[i] = -1.0f;
		m_tieBreakB[i] = -1.0f;
	}
	for (unsigned int i = 0; i < 9; ++i)
	{
		m_noCollectTime[i + 1] = 0.0f;
	}
	Race_GameTypeBase::Reset();
}

// The balloon a carrier tows, each frame. Five sways run back and forth: each speed moves towards
// its target speed (BalloonAccel), the sway angle moves by it and past its limit the sway turns
// round at a new speed. The first two sways push the balloon sideways and forwards, the other
// three (times BalloonAngleMul) turn it about the carrier's up, side and forward axes. The
// carrier's acceleration (at most m_fBalloonVehicleAccelMaxDistance long) drags a spring offset
// behind it: its velocity moves towards (acceleration - offset) * SpeedMul, held to MaxSpeed, at
// m_fBalloonVehicleAccel. The balloon sits BalloonHeight from the carrier's engine (or its body)
// along the track's up (or the world's) plus the sway and the offset. The chao node takes the
// turned matrix, the string runs from the engine to the balloon and the balloon arena takes the
// turned matrix at BalloonScale, lowered by BalloonHeightOffset along its up.

void Race_GameTypeCaptureChao::UpdateBalloon(Racer* racer, float dt)
{
	using namespace SlSimdMath;
	SlMat body(racer->GetPhysicsBody()->m_worldTransform);
	const SePtr<SeInstanceTransformNode > engine(
		static_cast<SeInstanceTransformNode*>(racer->GetEntity(::eVehicleType_Current)->FindNodeByName("engine_01").Get()));
	if (engine.Get() != 0)
	{
		const SlVec enginePosition(engine->m_world.row[3]);
		const SlVec local = InverseTransformPoint(enginePosition, racer->GetEntity(::eVehicleType_Current)->m_world);
		body.r[3] = SetW(TransformPoint(local, body), SlVec(cOne));
	}

	float turnUp = 0.0f;
	SlVector4 sway;
	SlVec(g_SlVector4_Zero).Store(sway);
	float turnSide = 0.0f;
	float turnForward = 0.0f;
	for (unsigned int i = 0; i < kNumBalloonSways; ++i)
	{
		if (m_swaySpeed[i] < m_swayTargetSpeed[i])
		{
			m_swaySpeed[i] += dt * m_fBalloonAccel;
			if (m_swayTargetSpeed[i] < m_swaySpeed[i])
			{
				m_swaySpeed[i] = m_swayTargetSpeed[i];
			}
		}
		else if (m_swayTargetSpeed[i] < m_swaySpeed[i])
		{
			m_swaySpeed[i] -= dt * m_fBalloonAccel;
			if (m_swaySpeed[i] < m_swayTargetSpeed[i])
			{
				m_swaySpeed[i] = m_swayTargetSpeed[i];
			}
		}
		const float angle = dt * m_swaySpeed[i] + m_swayAngle[i];
		m_swayAngle[i] = angle;
		if (angle * m_swayTargetSpeed[i] >= 0.0f && fabsf(angle) > m_swayLimit[i])
		{
			SetNewBalloonSpeed(racer, 0, i);
		}
		if (i == 0)
		{
			sway.X() = m_swayAngle[0];
		}
		else if (i == 1)
		{
			sway.Z() = m_swayAngle[1];
		}
		else if (i == 2)
		{
			turnUp = m_swayAngle[2] * m_fBalloonAngleMul;
		}
		else if (i == 3)
		{
			turnSide = m_swayAngle[3] * m_fBalloonAngleMul;
		}
		else
		{
			turnForward = m_fBalloonAngleMul * m_swayAngle[i];
		}
	}

	// the carrier's acceleration, backwards, at most MaxDistance long
	const float rate = dt == 0.0f ? 0.0f : -1.0f / dt;
	const SlVec accel = SlVec::Splat(rate) * (SlVec(racer->GetLinVelocity()) - SlVec(m_balloonVelocity));
	const SlVec scale = SplatX(InvLength(LengthSq3(accel)));
	float length = (scale * LengthSq3(accel)).X();
	if (!(length < m_fBalloonVehicleAccelMaxDistance))
	{
		length = m_fBalloonVehicleAccelMaxDistance;
	}
	SlVector4 target;
	((scale * accel * SlVec::Splat(length) - SlVec(m_balloonOffset)) * SlVec::Splat(m_fBalloonVehicleAccelSpeedMul)).Store(target);
	const float maxSpeed = m_fBalloonVehicleAccelMaxSpeed;
	if (target.X() < -maxSpeed)
	{
		target.X() = -maxSpeed;
	}
	else if (target.X() > maxSpeed)
	{
		target.X() = maxSpeed;
	}
	if (m_balloonOffsetVelocity.X() < target.X())
	{
		m_balloonOffsetVelocity.X() += dt * m_fBalloonVehicleAccel;
		if (target.X() < m_balloonOffsetVelocity.X())
		{
			m_balloonOffsetVelocity.X() = target.X();
		}
	}
	else if (target.X() < m_balloonOffsetVelocity.X())
	{
		m_balloonOffsetVelocity.X() -= dt * m_fBalloonVehicleAccel;
		if (m_balloonOffsetVelocity.X() < target.X())
		{
			m_balloonOffsetVelocity.X() = target.X();
		}
	}
	if (target.Y() < -maxSpeed)
	{
		target.Y() = -maxSpeed;
	}
	else if (target.Y() > maxSpeed)
	{
		target.Y() = maxSpeed;
	}
	if (m_balloonOffsetVelocity.Y() < target.Y())
	{
		m_balloonOffsetVelocity.Y() += dt * m_fBalloonVehicleAccel;
		if (target.Y() < m_balloonOffsetVelocity.Y())
		{
			m_balloonOffsetVelocity.Y() = target.Y();
		}
	}
	else if (target.Y() < m_balloonOffsetVelocity.Y())
	{
		m_balloonOffsetVelocity.Y() -= dt * m_fBalloonVehicleAccel;
		if (m_balloonOffsetVelocity.Y() < target.Y())
		{
			m_balloonOffsetVelocity.Y() = target.Y();
		}
	}
	if (target.Z() < -maxSpeed)
	{
		target.Z() = -maxSpeed;
	}
	else if (target.Z() > maxSpeed)
	{
		target.Z() = maxSpeed;
	}
	if (m_balloonOffsetVelocity.Z() < target.Z())
	{
		m_balloonOffsetVelocity.Z() += dt * m_fBalloonVehicleAccel;
		if (target.Z() < m_balloonOffsetVelocity.Z())
		{
			m_balloonOffsetVelocity.Z() = target.Z();
		}
	}
	else if (target.Z() < m_balloonOffsetVelocity.Z())
	{
		m_balloonOffsetVelocity.Z() -= dt * m_fBalloonVehicleAccel;
		if (m_balloonOffsetVelocity.Z() < target.Z())
		{
			m_balloonOffsetVelocity.Z() = target.Z();
		}
	}
	(SlVec(m_balloonOffsetVelocity) * SlVec::Splat(dt) + SlVec(m_balloonOffset)).Store(m_balloonOffset);
	const SlVec drift = SlVec(sway) + SlVec(m_balloonOffset);
	m_balloonVelocity = racer->GetLinVelocity();

	// the balloon's place: BalloonHeight up from the carrier, pushed by the sway and the offset
	const SlVec height = SlVec::Splat(m_fBalloonHeight);
	SlVec up;
	if (racer->m_driveMode != ::eDriveMode_Car)
	{
		up = SlVec(*racer->GetTrackUp());
	}
	else
	{
		up = SlVec(g_SlVector4_YAxis);
	}
	const SlVec balloon = body.r[3] + Normalise3(up * height + drift) * SlVec::Splat(m_fBalloonHeight);

	SlMat turned(body.r[0], body.r[1], body.r[2], balloon);
	{
		const SlVector4 quat = QuaternionAxisAngle(turned.r[1], turnUp * 0.5f);
		SlVec row0, row1, row2;
		QuaternionRows(quat, row0, row1, row2);
		turned = Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), turned);
	}
	{
		const SlVector4 quat = QuaternionAxisAngle(turned.r[0], turnSide * 0.5f);
		SlVec row0, row1, row2;
		QuaternionRows(quat, row0, row1, row2);
		turned = Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), turned);
	}
	{
		const SlVector4 quat = QuaternionAxisAngle(turned.r[2], turnForward * 0.5f);
		SlVec row0, row1, row2;
		QuaternionRows(quat, row0, row1, row2);
		turned = Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), turned);
	}

	if (m_groundArena.GetNode().Get() != 0)
	{
		{
			const SePtr<SeNodeBase > node3 = m_groundArena.GetNode();
			{
				SeInstanceTransformNode* const target3 = static_cast<SeInstanceTransformNode*>(node3.Get());
				turned.Store(target3->m_local);
				target3->m_bLocalChanged = 1;
				target3->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(target3->m_initialMatrix, target3->m_local);
				}
			}
		}
		{
			const SePtr<SeNodeBase > node3 = m_groundArena.GetNode();
			SeInstanceTransformNode* const target3 = static_cast<SeInstanceTransformNode*>(node3.Get());
			turned.Store(target3->m_world);
			target3->SignalDirty();
		}
	}

	if (m_chaoNode.Get() != 0)
	{
		// the string: from the carrier to the balloon, square to the carrier's side and forward
		const SlVec along = balloon - body.r[3];
		const SlMat string(Normalise3(Cross3(along, body.r[2])), Normalise3(Cross3(along, body.r[0])), along, body.r[3]);
		{
			SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(m_chaoNode.Get());
			string.Store(target->m_local);
			target->m_bLocalChanged = 1;
			target->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
			}
		}
		SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_chaoNode.Get());
		string.Store(node->m_world);
		node->SignalDirty();
	}

	const SlVec size = SlVec::Splat(m_fBalloonScale);
	const SlVec scaledUp = size * turned.r[1];
	const SlMat scaled(size * turned.r[0], scaledUp, size * turned.r[2],
		turned.r[3] - scaledUp * SlVec::Splat(m_fBalloonHeightOffset));
	if (m_chaoArena.GetNode().Get() != 0)
	{
		{
			const SePtr<SeNodeBase > node5 = m_chaoArena.GetNode();
			{
				SeInstanceTransformNode* const target5 = static_cast<SeInstanceTransformNode*>(node5.Get());
				scaled.Store(target5->m_local);
				target5->m_bLocalChanged = 1;
				target5->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(target5->m_initialMatrix, target5->m_local);
				}
			}
		}
		{
			const SePtr<SeNodeBase > node5 = m_chaoArena.GetNode();
			SeInstanceTransformNode* const target5 = static_cast<SeInstanceTransformNode*>(node5.Get());
			scaled.Store(target5->m_world);
			target5->SignalDirty();
		}
	}
}

// A dropped chao's flight (state 7): the time left runs down, the velocity takes the gravity and
// the chao's node moves (its matrices keep their rotation); when the time is up it lands at the
// drop point.
void Race_GameTypeCaptureChao::UpdateChaoFlight(float dt)
{
	using namespace SlSimdMath;
	const float left = m_flightTime - dt;
	m_flightTime = left;
	if (left > 0.0f)
	{
		SlVector4& velocity = m_flightVelocity;
		(SlVec::Splat(dt) * m_flightGravity + velocity).Store(velocity);
		SlVector4& position = m_flightStart;
		(SlVec::Splat(dt) * velocity + position).Store(position);
		ArenaObject& chao = m_groundArena;
		if (chao.GetNode().Get() != 0)
		{
			SlMatrix4R rows;
			{
				const SePtr<SeNodeBase > node = chao.GetNode();
				const SlMatrix4& world = static_cast<SeInstanceTransformNode*>(node.Get())->m_world;
				SlVec(world.row[0]).Store(rows.row[0]);
				SlVec(world.row[1]).Store(rows.row[1]);
				SlVec(world.row[2]).Store(rows.row[2]);
			}
			SlVec(position).Store(rows.row[3]);
			{
				const SePtr<SeNodeBase > node = chao.GetNode();
				SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
				SlSimdMath::CopyMatrix(transform->m_local, rows.AsMatrix4());
				transform->m_bLocalChanged = 1;
				transform->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(transform->m_initialMatrix, transform->m_local);
				}
			}
			{
				const SePtr<SeNodeBase > node = chao.GetNode();
				CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_world, rows.AsMatrix4());
				static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
			}
		}
	}
	else
	{
		SetChaoOnFloor(m_flightTarget, false);
	}
}

void Race_GameTypeCaptureChao::RaceEventInterface(int racerIndex, int event, int value, void* data)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0 || racer->m_control == EControlType_Remote || racer->m_control == EControlType_RemoteAI)
	{
		return;
	}
	if (event == ::kRaceEvent_WeaponHit)
	{
		const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
		const SlSimdMath::SlVector4& from = static_cast<const WeaponObject*>(data)->m_direction;
		SlSimdMath::SlVector4 thrown;
		(SlSimdMath::Normalise3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(from)) * kHitThrow).Store(thrown);
		if (racerIndex == m_carrier)
		{
			DropMessage(racerIndex, thrown, 0);
		}
	}
	else if (event == kEvent_Drop)
	{
		if (racerIndex == m_carrier)
		{
			if (value == 1)
			{
				DropMessage(racerIndex, g_SlVector4_Zero, 0);
				return;
			}
			Race_GameTypeBase::SendNetMessage_RaceModeEvent(racerIndex, kEvent_Deposit, 0, 0);
		}
	}
	else if (event == HASH_CollectAnObject && racerIndex != m_carrier
		&& (m_chaoState == CaptureChaoState_OnFloor || m_chaoState == CaptureChaoState_Dropping)
		&& m_noCollectTime[racerIndex] == 0.0f)
	{
		CollectMessage(racerIndex);
	}
}

void Race_GameTypeCaptureChao::Spawn(int point)
{
	const bool ready = m_spawnPoints[point].Get() != 0 && m_groundArena.GetNode().Get() != 0;
	if (!ready)
	{
		return;
	}
	m_spawnIndex = point;
	SlSimdMath::SlVector4 position;
	position = static_cast<SeInstanceTransformNode*>(m_spawnPoints[point].Get())->m_world.row[3];
	SlSimdMath::SlVector4 down;
	SlSimdMath::SlVec(0.0f, kSpawnRayDrop, 0.0f, 0.0f).Store(down);
	if (m_ray.RayCast(position, down, kSpawnRayFlags, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		SlSimdMath::SlVector4 hit;
		hit = m_ray.m_pResults[0].m_point;
		position.Y() = hit.Y();
	}
	SetChaoOnFloor(position, true);
	Announcer::PlayAnnouncerShout(HASH_Chao_Spawned, 0, 250, 2000);
}

// After the physics step. The chao spins (three radians a second about its up). Carried (state
// 6), the carrier tows it as a balloon: the ground chao hides and the balloon and its string
// show; in flight (7) it moves on; on the floor or dropping (4, 5, 7) the ground chao shows,
// otherwise it hides, and away from a carrier the balloon and string hide. Each racer's timers
// run (the tie-break times count up once set, the no-collect time down to 0) and, while the mode
// runs (run state 5), the nav marker of each racer that is not out shows the deposit point (up
// by the UFO height and marker offset) and the chao (BalloonMarkerOffset up its node, white on
// the floor, red when another racer carries it); the carrier's marker goes and the carrier drives
// at CarrierSpeedMul. With CarrierCantFire the carrier holds the no-weapons status and loses its
// weapon. Then the chao's destination is updated and the three arena objects.
void Race_GameTypeCaptureChao::OnPostIntegrate(float dt)
{
	using namespace SlSimdMath;
	ArenaObject& chao = m_groundArena;
	if (chao.GetNode().Get() != 0)
	{
		SlMatrix4 spun;
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			CopyMatrix(spun, static_cast<SeInstanceTransformNode*>(node.Get())->m_world);
		}
		SlMatrix4_PreRotateY(&spun, dt * kChaoSpinRate);
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			{
				SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
				SlSimdMath::CopyMatrix(target->m_local, spun);
				target->m_bLocalChanged = 1;
				target->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
				}
			}
		}
		{
			const SePtr<SeNodeBase > node = chao.GetNode();
			SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
			CopyMatrix(target->m_world, spun);
			target->SignalDirty();
		}
		const CaptureChaoState state = m_chaoState;
		if (state == CaptureChaoState_Carried)
		{
			if (chao.GetNode().Get() != 0)
			{
				Racer* const carrier = RaceHandler::GetCar(m_carrier);
				if (carrier != 0)
				{
					UpdateBalloon(carrier, dt);
				}
			}
			chao.GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			if (m_chaoArena.GetNode().Get() != 0)
			{
				m_chaoArena.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
			if (m_chaoNode.Get() != 0)
			{
				m_chaoNode.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
		}
		else
		{
			if (state == CaptureChaoState_OnFloor || state == CaptureChaoState_Dropping || state == CaptureChaoState_Flying)
			{
				if (state == CaptureChaoState_Flying)
				{
					UpdateChaoFlight(dt);
				}
				chao.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				if (m_chaoArena.GetNode().Get() != 0)
				{
					m_chaoArena.GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
			else
			{
				chao.GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				if (m_chaoArena.GetNode().Get() != 0)
				{
					m_chaoArena.GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
			if (m_chaoNode.Get() != 0)
			{
				m_chaoNode.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}

	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		if (m_tieBreakA[i] != -1.0f)
		{
			m_tieBreakA[i] = dt + m_tieBreakA[i];
		}
		if (m_tieBreakB[i] != -1.0f)
		{
			m_tieBreakB[i] = dt + m_tieBreakB[i];
		}
		if (m_noCollectTime[i] > 0.0f)
		{
			const float left = m_noCollectTime[i] - dt;
			m_noCollectTime[i] = left;
			if (left <= 0.0f)
			{
				m_noCollectTime[i] = 0.0f;
			}
		}
		float speedMul = 1.0f;
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				if (m_runState == kGameTypeState_Running)
				{
					marker->m_distanceScaled[1] = 1;
					marker->m_distanceScaled[0] = 1;
					marker->m_scales[1] = m_ChaoMarkerScale;
					marker->m_scales[0] = m_ChaoMarkerScale;
					if (m_deposit == -1 || m_depositPoints[m_deposit].Get() == 0)
					{
						marker->Disable(1);
					}
					else
					{
						const SeInstanceTransformNode* const deposit = static_cast<SeInstanceTransformNode*>(m_depositPoints[m_deposit].Get());
						const float lift = m_fUFOHeight + m_fUFOMarkerOffset;
						SlVector4 target;
						(SlVec::Splat(lift) * SlVec(deposit->m_world.row[1]) + SlVec(deposit->m_world.row[3])).Store(target);
						marker->SetTargetPosn(target, 1);
						marker->Enable(0, 1, 1);
						marker->m_icons[1] = kIcon_Deposit;
						marker->m_colours[1] = SlColourStatic<SlColourRGBA>::GREEN;
					}
					const CaptureChaoState state = m_chaoState;
					if (state == CaptureChaoState_CountDown || state == CaptureChaoState_Complete || state == CaptureChaoState_GameOverDelay)
					{
						marker->Disable(0);
					}
					else if (state == CaptureChaoState_OnFloor || state == CaptureChaoState_Dropping || state == CaptureChaoState_Flying)
					{
						marker->Enable(0, 0, 1);
						SlVector4 target;
						using namespace SlSimdMath;
						SlVec position;
						{
							const SePtr<SeNodeBase > node3 = m_groundArena.GetNode();
							position = SlVec(static_cast<SeInstanceTransformNode*>(node3.Get())->m_world.row[3]);
						}
						const SlVec lift2 = SlVec::Splat(Race_GameTypeCaptureChao::m_fBalloonMarkerOffset);
						{
							const SePtr<SeNodeBase > node3 = m_groundArena.GetNode();
							(lift2 * SlVec(static_cast<SeInstanceTransformNode*>(node3.Get())->m_world.row[1]) + position).Store(target);
						}
						marker->SetTargetPosn(target, 0);
						marker->m_icons[0] = kIcon_Chao;
						marker->m_colours[0] = SlColourStatic<SlColourRGBA>::WHITE;
					}
					else if (state == CaptureChaoState_Carried)
					{
						if (m_carrier == i)
						{
							speedMul = m_fCarrierSpeedMul;
							marker->Disable(0);
						}
						else
						{
							marker->Enable(0, 0, 1);
							SlVector4 target;
							using namespace SlSimdMath;
							SlVec position2;
							{
								const SePtr<SeNodeBase > node5 = m_groundArena.GetNode();
								position2 = SlVec(static_cast<SeInstanceTransformNode*>(node5.Get())->m_world.row[3]);
							}
							const SlVec lift3 = SlVec::Splat(Race_GameTypeCaptureChao::m_fBalloonMarkerOffset);
							{
								const SePtr<SeNodeBase > node5 = m_groundArena.GetNode();
								(lift3 * SlVec(static_cast<SeInstanceTransformNode*>(node5.Get())->m_world.row[1]) + position2).Store(target);
							}
							marker->SetTargetPosn(target, 0);
							marker->m_icons[0] = kIcon_Chao;
							marker->m_colours[0] = SlColourStatic<SlColourRGBA>::RED;
						}
					}
				}
				else
				{
					marker->Disable(0xFFFFFFFF);
				}
			}
		}
		if (m_bCarrierCantFire == 0 || m_carrier != i)
		{
			racer->m_statusController.ClearStatus(::status_GameModeFlag);
		}
		else
		{
			racer->m_statusController.SetStatus(::status_GameModeFlag,
				kCarrierCantFireTime);
			Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0)
			{
				inventory->RemoveWeapon(0);
			}
		}
		racer->m_speedMul2 = speedMul;
	}
	UpdateChaoDestination(dt);
	m_groundArena.Update();
	m_chaoArena.Update();
	m_ufoArena.Update();
}

void PopulateChaoScoredHashes()
{
	g_ChaoScoredHashes[Hash("aiai")] = HASH_aiai_ChaoScored;
	g_ChaoScoredHashes[Hash("avatar")] = HASH_avatar_ChaoScored;
	g_ChaoScoredHashes[Hash("alexkidd")] = HASH_alexkidd_ChaoScored;
	g_ChaoScoredHashes[Hash("amigo")] = HASH_amigo_ChaoScored;
	g_ChaoScoredHashes[Hash("amy")] = HASH_amy_ChaoScored;
	g_ChaoScoredHashes[Hash("bdjoe")] = HASH_bdjoe_ChaoScored;
	g_ChaoScoredHashes[Hash("beat")] = HASH_beat_ChaoScored;
	g_ChaoScoredHashes[Hash("danicapatrick")] = HASH_danica_ChaoScored;
	g_ChaoScoredHashes[Hash("eggman")] = HASH_eggman_ChaoScored;
	g_ChaoScoredHashes[Hash("footballmanager")] = HASH_footballmanager_ChaoScored;
	g_ChaoScoredHashes[Hash("gilius")] = HASH_gilius_ChaoScored;
	g_ChaoScoredHashes[Hash("gum")] = HASH_gum_ChaoScored;
	g_ChaoScoredHashes[Hash("joemusashi")] = HASH_joemusashi_ChaoScored;
	g_ChaoScoredHashes[Hash("knuckles")] = HASH_knuckles_ChaoScored;
	g_ChaoScoredHashes[Hash("meemee")] = HASH_meemee_ChaoScored;
	g_ChaoScoredHashes[Hash("metalsonic")] = HASH_metalsonic_ChaoScored;
	g_ChaoScoredHashes[Hash("mii")] = HASH_mii_ChaoScored;
	g_ChaoScoredHashes[Hash("nights")] = HASH_nights_ChaoScored;
	g_ChaoScoredHashes[Hash("pudding")] = HASH_pudding_ChaoScored;
	g_ChaoScoredHashes[Hash("reala")] = HASH_reala_ChaoScored;
	g_ChaoScoredHashes[Hash("segabot")] = 0xE61E5F85;
	g_ChaoScoredHashes[Hash("shadow")] = HASH_shadow_ChaoScored;
	g_ChaoScoredHashes[Hash("shogun")] = HASH_shogun_ChaoScored;
	g_ChaoScoredHashes[Hash("sonic")] = HASH_sonic_ChaoScored;
	g_ChaoScoredHashes[Hash("tails")] = HASH_tails_ChaoScored;
	g_ChaoScoredHashes[Hash("teamfortress")] = HASH_teamfortress_ChaoScored;
	g_ChaoScoredHashes[Hash("ulala")] = HASH_ulala_ChaoScored;
	g_ChaoScoredHashes[Hash("vyse")] = HASH_vyse_ChaoScored;
	g_ChaoScoredHashes[Hash("wreckitralph")] = HASH_wreckitralph_ChaoScored;
	{
		unsigned int& value = g_ChaoScoredHashes[Hash("winter")];
		value = Hash("winter_ChaoScored");
	}
	{
		unsigned int& value = g_ChaoScoredHashes[Hash("summer")];
		value = Hash("summer_ChaoScored");
	}
	{
		unsigned int& value = g_ChaoScoredHashes[Hash("yogscast")];
		value = Hash("yogscast_ChaoScored");
	}
	{
		unsigned int& value = g_ChaoScoredHashes[Hash("dragon")];
		value = Hash("dragon_ChaoScored");
	}
}

void PopulateChaoScoredHashes2()
{
	g_ChaoScoredHashes2[Hash("aiai")] = HASH_aiai_Scores;
	g_ChaoScoredHashes2[Hash("avatar")] = HASH_avatar_Scores;
	g_ChaoScoredHashes2[Hash("alexkidd")] = HASH_alexkidd_Scores;
	g_ChaoScoredHashes2[Hash("amigo")] = HASH_amigo_ChaoScored;
	g_ChaoScoredHashes2[Hash("amy")] = HASH_amy_Scores;
	g_ChaoScoredHashes2[Hash("bdjoe")] = HASH_bdjoe_Scores;
	g_ChaoScoredHashes2[Hash("beat")] = HASH_beat_Scores;
	g_ChaoScoredHashes2[Hash("danicapatrick")] = HASH_danicapatrick_Scores;
	g_ChaoScoredHashes2[Hash("eggman")] = HASH_eggman_Scores;
	g_ChaoScoredHashes2[Hash("footballmanager")] = HASH_footballmanager_Scores;
	g_ChaoScoredHashes2[Hash("gilius")] = HASH_gilius_Scores;
	g_ChaoScoredHashes2[Hash("gum")] = HASH_gum_Scores;
	g_ChaoScoredHashes2[Hash("joemusashi")] = HASH_joemusashi_Scores;
	g_ChaoScoredHashes2[Hash("knuckles")] = HASH_knuckles_Scores;
	g_ChaoScoredHashes2[Hash("meemee")] = HASH_meemee_Scores;
	g_ChaoScoredHashes2[Hash("metalsonic")] = HASH_metalsonic_Scores;
	g_ChaoScoredHashes2[Hash("mii")] = HASH_mii_Scores;
	g_ChaoScoredHashes2[Hash("nights")] = HASH_nights_Scores;
	g_ChaoScoredHashes2[Hash("pudding")] = HASH_pudding_Scores;
	g_ChaoScoredHashes2[Hash("reala")] = HASH_reala_Scores;
	g_ChaoScoredHashes2[Hash("segabot")] = HASH_segabot_Scores;
	g_ChaoScoredHashes2[Hash("shadow")] = HASH_shadow_Scores;
	g_ChaoScoredHashes2[Hash("shogun")] = HASH_shogun_Scores;
	g_ChaoScoredHashes2[Hash("sonic")] = HASH_sonic_Scores;
	g_ChaoScoredHashes2[Hash("tails")] = HASH_tails_Scores;
	g_ChaoScoredHashes2[Hash("teamfortress")] = HASH_teamfortress_Scores;
	g_ChaoScoredHashes2[Hash("ulala")] = HASH_ulala_Scores;
	g_ChaoScoredHashes2[Hash("vyse")] = HASH_vyse_Scores;
	g_ChaoScoredHashes2[Hash("wreckitralph")] = HASH_wreckitralph_Scores;
	{
		unsigned int& value = g_ChaoScoredHashes2[Hash("winter")];
		value = Hash("winter_Scores");
	}
	{
		unsigned int& value = g_ChaoScoredHashes2[Hash("summer")];
		value = Hash("summer_Scores");
	}
	{
		unsigned int& value = g_ChaoScoredHashes2[Hash("yogscast")];
		value = Hash("yogscast_Scores");
	}
	{
		unsigned int& value = g_ChaoScoredHashes2[Hash("dragon")];
		value = Hash("dragon_Scores");
	}
}

void PopulateChaoDroppedHashes()
{
	g_ChaoDroppedHashes[Hash("aiai")] = HASH_aiai_DroppedChao;
	g_ChaoDroppedHashes[Hash("avatar")] = HASH_avatar_DroppedChao;
	g_ChaoDroppedHashes[Hash("alexkidd")] = HASH_alexkidd_DroppedChao;
	g_ChaoDroppedHashes[Hash("amigo")] = HASH_amigo_DroppedChao;
	g_ChaoDroppedHashes[Hash("amy")] = HASH_amy_DroppedChao;
	g_ChaoDroppedHashes[Hash("bdjoe")] = HASH_bdjoe_DroppedChao;
	g_ChaoDroppedHashes[Hash("beat")] = HASH_beat_DroppedChao;
	g_ChaoDroppedHashes[Hash("danicapatrick")] = HASH_danicapatrick_DroppedChao;
	g_ChaoDroppedHashes[Hash("eggman")] = HASH_eggman_DroppedChao;
	g_ChaoDroppedHashes[Hash("footballmanager")] = HASH_footballmanager_DroppedChao;
	g_ChaoDroppedHashes[Hash("gilius")] = HASH_gilius_DroppedChao;
	g_ChaoDroppedHashes[Hash("gum")] = HASH_gum_DroppedChao;
	g_ChaoDroppedHashes[Hash("joemusashi")] = HASH_joemusashi_DroppedChao;
	g_ChaoDroppedHashes[Hash("knuckles")] = HASH_knuckles_DroppedChao;
	g_ChaoDroppedHashes[Hash("meemee")] = HASH_meemee_DroppedChao;
	g_ChaoDroppedHashes[Hash("metalsonic")] = HASH_metalsonic_DroppedChao;
	g_ChaoDroppedHashes[Hash("mii")] = HASH_mii_DroppedChao;
	g_ChaoDroppedHashes[Hash("nights")] = HASH_nights_DroppedChao;
	g_ChaoDroppedHashes[Hash("pudding")] = HASH_pudding_DroppedChao;
	g_ChaoDroppedHashes[Hash("reala")] = HASH_reala_DroppedChao;
	g_ChaoDroppedHashes[Hash("segabot")] = HASH_segabot_DroppedChao;
	g_ChaoDroppedHashes[Hash("shadow")] = HASH_shadow_DroppedChao;
	g_ChaoDroppedHashes[Hash("shogun")] = HASH_shogun_DroppedChao;
	g_ChaoDroppedHashes[Hash("sonic")] = HASH_sonic_DroppedChao;
	g_ChaoDroppedHashes[Hash("tails")] = HASH_tails_DroppedChao;
	g_ChaoDroppedHashes[Hash("teamfortress")] = HASH_teamfortress_DroppedChao;
	g_ChaoDroppedHashes[Hash("ulala")] = HASH_ulala_DroppedChao;
	g_ChaoDroppedHashes[Hash("vyse")] = HASH_vyse_DroppedChao;
	g_ChaoDroppedHashes[Hash("wreckitralph")] = HASH_wreckitralph_DroppedChao;
	{
		unsigned int& value = g_ChaoDroppedHashes[Hash("winter")];
		value = Hash("winter_DroppedChao");
	}
	{
		unsigned int& value = g_ChaoDroppedHashes[Hash("summer")];
		value = Hash("summer_DroppedChao");
	}
	{
		unsigned int& value = g_ChaoDroppedHashes[Hash("yogscast")];
		value = Hash("yogscast_DroppedChao");
	}
	{
		unsigned int& value = g_ChaoDroppedHashes[Hash("dragon")];
		value = Hash("dragon_DroppedChao");
	}
}

void PopulateChaoHasHashes()
{
	g_ChaoHasHashes[Hash("aiai")] = HASH_aiai_HasChao;
	g_ChaoHasHashes[Hash("avatar")] = HASH_avatar_HasChao;
	g_ChaoHasHashes[Hash("alexkidd")] = HASH_alexkidd_HasChao;
	g_ChaoHasHashes[Hash("amigo")] = HASH_amigo_HasChao;
	g_ChaoHasHashes[Hash("amy")] = HASH_amy_HasChao;
	g_ChaoHasHashes[Hash("bdjoe")] = HASH_bdjoe_HasChao;
	g_ChaoHasHashes[Hash("beat")] = HASH_beat_HasChao;
	g_ChaoHasHashes[Hash("danicapatrick")] = HASH_danicapatrick_HasChao;
	g_ChaoHasHashes[Hash("eggman")] = HASH_eggman_HasChao;
	g_ChaoHasHashes[Hash("footballmanager")] = 0xC032F68C;
	g_ChaoHasHashes[Hash("gilius")] = 0x46808D2B;
	g_ChaoHasHashes[Hash("gum")] = HASH_gum_HasChao;
	g_ChaoHasHashes[Hash("joemusashi")] = HASH_joemusashi_HasChao;
	g_ChaoHasHashes[Hash("knuckles")] = HASH_knuckles_HasChao;
	g_ChaoHasHashes[Hash("meemee")] = HASH_meemee_HasChao;
	g_ChaoHasHashes[Hash("metalsonic")] = HASH_metalsonic_HasChao;
	g_ChaoHasHashes[Hash("mii")] = HASH_mii_HasChao;
	g_ChaoHasHashes[Hash("nights")] = HASH_nights_HasChao;
	g_ChaoHasHashes[Hash("pudding")] = HASH_pudding_HasChao;
	g_ChaoHasHashes[Hash("reala")] = HASH_reala_HasChao;
	g_ChaoHasHashes[Hash("segabot")] = HASH_segabot_HasChao;
	g_ChaoHasHashes[Hash("shadow")] = HASH_shadow_HasChao;
	g_ChaoHasHashes[Hash("shogun")] = HASH_shogun_HasChao;
	g_ChaoHasHashes[Hash("sonic")] = HASH_sonic_HasChao;
	g_ChaoHasHashes[Hash("tails")] = HASH_tails_HasChao;
	g_ChaoHasHashes[Hash("teamfortress")] = HASH_teamfortress_HasChao;
	g_ChaoHasHashes[Hash("ulala")] = HASH_ulala_HasChao;
	g_ChaoHasHashes[Hash("vyse")] = HASH_vyse_HasChao;
	g_ChaoHasHashes[Hash("wreckitralph")] = HASH_wreckitralph_HasChao;
	{
		unsigned int& value = g_ChaoHasHashes[Hash("winter")];
		value = Hash("winter_HasChao");
	}
	{
		unsigned int& value = g_ChaoHasHashes[Hash("summer")];
		value = Hash("summer_HasChao");
	}
	{
		unsigned int& value = g_ChaoHasHashes[Hash("yogscast")];
		value = Hash("yogscast_HasChao");
	}
	{
		unsigned int& value = g_ChaoHasHashes[Hash("dragon")];
		value = Hash("dragon_HasChao");
	}
}

Race_GameTypeCaptureChao::Race_GameTypeCaptureChao()
{
	PopulateChaoScoredHashes();
	PopulateChaoHasHashes();
	PopulateChaoDroppedHashes();
	PopulateChaoScoredHashes2();
	Init();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

// A racer collects the chao (stolen: taken from another racer): the collect sound, the balloon
// follows the racer (state 6), the racer's first tie break starts, the spawn effect stops and the
// chao's collision goes off; the pick-up effect plays where the chao was; "CHAO_STOLEN" (for a
// steal) and the racer's score and reaction; a new deposit point gets the destination and its
// effect; a human sees the chao tutorial once; otherwise "CHAO_COLLECTED" and the announcer (the
// character's own line half of the time).
void Race_GameTypeCaptureChao::Collect(int racerIndex, int deposit, unsigned int stolen)
{
	RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Collect"), 0, 0);
	int announce = 1;
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	SetNewBalloonSpeed(racer, 1, kAllSways);
	m_chaoState = CaptureChaoState_Carried;
	m_carrier = racerIndex;
	if (m_tieBreakB[racerIndex] == -1.0f)
	{
		m_tieBreakB[racerIndex] = 0.0f;
	}
	m_glowZoneEffect.Stop();
	ArenaObject& chao = m_groundArena;
	if (chao.GetNode().Get() != 0)
	{
		chao.SetCollisionEnabled(0);
	}
	if (racer != 0)
	{
		if (chao.GetNode().Get() != 0)
		{
			SlSimdMath::SlVector4 where;
			{
				const SePtr<SeNodeBase > node = chao.GetNode();
				where = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
			}
			GameEffectParticleSystem& effect = m_pickupEffect;
			effect.Start(0.0f);
			effect.Restart();
			effect.SetParticleSystemWorldTransform(where, 0);
		}
		SMS::MsgParam wasStolen(0);
		if (stolen != 0)
		{
			wasStolen.m_uint = 1;
			Race_GameTypeBase::ShowGlobalText(ToolSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_STOLEN")), g_k_TEXT_DISPLAY_TIME, 0, 0);
			announce = 0;
		}
		racer->HandleScoringMessage(HASH_Score_CapturechaoStealchao, &wasStolen, 1);
		if (wasStolen.m_uint != 0)
		{
			racer->RequestRacerReaction(HASH_Reaction_HappyBig, 0.0f, 1);
		}
		else
		{
			racer->RequestRacerReaction(HASH_Reaction_Happy, 0.0f, 1);
		}
	}
	void* const point = m_depositPoints[deposit].Get();
	if (point != 0 && deposit != m_deposit)
	{
		m_deposit = deposit;
		m_dropRacer = deposit;
		UpdateChaoDestination(0.0f);
		const SlSimdMath::SlMatrix4 world = static_cast<SeInstanceTransformNode*>(m_depositPoints[deposit].Get())->m_world;
		GameEffectParticleSystem& effect = m_targetZoneEffect;
		effect.Start(0.0f);
		effect.SetParticleSystemWorldTransform(world.row[3], 0);
	}
	if (racer != 0)
	{
		const int control = racer->m_control;
		::User* const user = racer->m_pUser;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			user != 0 && user->HasPassedTutorial(TUTORIAL_CAPTURE_THE_CHAO_RETURN) == 0)
		{
			user->ActivateTutorial(TUTORIAL_CAPTURE_THE_CHAO_RETURN, 6.0f, 1);
		}
	}
	if (announce == 0)
	{
		return;
	}
	Race_GameTypeBase::ShowGlobalText(ToolSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_COLLECTED")), g_k_TEXT_DISPLAY_TIME, 0, 0);
	unsigned int shout = HASH_Chao_Collected;
	if ((RandGame.genrand_u32() & 1) != 0 && racer != 0)
	{
		shout = g_ChaoHasHashes[racer->m_pRacerInfo->m_hash];
	}
	Announcer::PlayAnnouncerShout(shout, 0, 250, 2000);
}

void Race_GameTypeCaptureChao::Transfer(int from, int to)
{
	Racer* const loser = from != -1 ? RaceHandler::GetCar(from) : 0;
	Racer* const winner = to != -1 ? RaceHandler::GetCar(to) : 0;
	if (loser != 0)
	{
		GenHashTable_AnimationHashes reaction;
		reaction = HASH_Reaction_Sad;
		loser->RequestRacerReaction(reaction, 0.0f, 1);
		ExplodeRacer(loser);
		SlowdownSeverity severity;
		severity.m_value = SlowdownSeverity::kSeverity_Heavy;
		WeaponObject::ApplyFullWeaponEffect(loser, ::status_SpinOut, severity);
		m_noCollectTime[from] = m_fSpinoutNoCollectTime;
	}
	if (winner != 0)
	{
		SMS::MsgParam stolenFrom(from);
		winner->HandleScoringMessage(HASH_Score_CapturechaoDropchao, &stolenFrom, 1);
	}
	Collect(to, m_deposit, 1);
}

void Race_GameTypeCaptureChao::Drop(float time, const SlSimdMath::SlVector4& point, int racerIndex)
{
	using namespace SlSimdMath;
	m_carrier = -1;
	Racer* const racer = racerIndex != -1 ? RaceHandler::GetCar(racerIndex) : 0;
	if (racer != 0)
	{
		GenHashTable_AnimationHashes reaction;
		reaction = HASH_Reaction_Sad;
		racer->RequestRacerReaction(reaction, 0.0f, 1);
		const int control = racer->m_control;
		::User* const user = racer->m_pUser;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			user != 0 && user->m_tutorialShown == TUTORIAL_CAPTURE_THE_CHAO_RETURN)
		{
			user->DeactivateTutorial(TUTORIAL_CAPTURE_THE_CHAO_RETURN, 0.0f);
		}
	}
	Race_GameTypeBase::ShowGlobalText(ToolSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_DROPPED")), g_k_TEXT_DISPLAY_TIME, 0, 0);
	unsigned int shout = HASH_Chao_Dropped;
	if ((RandGame.genrand_u32() & 1) != 0 && racer != 0)
	{
		shout = g_ChaoDroppedHashes[racer->m_pRacerInfo->m_hash];
	}
	Announcer::PlayAnnouncerShout(shout, 0, 250, 2000);
	RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Drop"), 0, 0);

	const ArenaObject& chao = m_groundArena;
	if (chao.GetNode().Get() == 0 || time == 0.0f)
	{
		SetChaoOnFloor(point, false);
		return;
	}
	m_timeSinceSpawn = 0.0f;
	m_chaoState = CaptureChaoState_Flying;
	m_flightTime = time;
	m_carrier = -1;
	m_flightTarget = point;
	// the node is asked for twice (the test and the read)
	const SlSimdMath::SlVector4& start = chao.GetNode().Get() != 0 ?
		static_cast<SeInstanceTransformNode*>(chao.GetNode().Get())->m_world.row[3] : m_flightTarget;
	m_flightStart = start;
	const SlVec offset = SlVec(point) - m_flightStart;
	SlVec up = SlVec(g_SlVector4_YAxis);
	if (racer != 0 && racer->m_driveMode != ::eDriveMode_Car)
	{
		up = SlVec(*racer->GetTrackUp());
	}
	// the part of the offset along up, and the rest
	const float rise = Dot3(offset, up).X();
	const SlVec across = offset - Dot3Splat(offset, up) * up;
	const SlVec inverse = SplatX(InvLength(Dot3(across, across)));
	const float acrossSpeed = (Dot3(across, across) * inverse).X() / time;
	const float upSpeed = (m_fDropGravity * 0.5f * time * time + rise) / time;
	(SlVec::Splat(acrossSpeed) * (inverse * across) + SlVec::Splat(upSpeed) * up).Store(m_flightVelocity);
	(SplatX(SlVec(_mm_set_ss(-m_fDropGravity))) * up).Store(m_flightGravity);
}

void Race_GameTypeCaptureChao::Deposit(int racerIndex, int)
{
	const int carrier = m_carrier;
	Racer* const racer = (RaceHandler::m_ppCar == 0 || carrier < 0 || carrier >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[carrier];
	bool gameOver = false;
	if (racer != 0)
	{
		m_tieBreakA[carrier] = 0.0f;
		m_tieBreakB[m_carrier] = -1.0f;
		const ArenaObject& chao = m_groundArena;
		if (chao.GetNode().Get() != 0)
		{
			SlSimdMath::SlVector4 where;
			{
				const SePtr<SeNodeBase > node = chao.GetNode();
				where = SlSimdMath::SlVec(static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3]);
			}
			GameEffectParticleSystem& effect = m_scoreEffect;
			effect.Start(0.0f);
			effect.Restart();
			effect.SetParticleSystemWorldTransform(where, 0);
		}
		RacerStats* const stats = racer->m_pRacerStats;
		if (stats != 0)
		{
			++stats->m_numChaos;
		}
		if (racer->IsLocallyControlled() && racerIndex == m_carrier)
		{
			GenHashTable_AnimationHashes reaction;
			reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
			RaceHandler::GetCar(racerIndex)->RequestRacerReaction(reaction, 0.0f, 1);
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				if (i != racerIndex)
				{
					GenHashTable_AnimationHashes reaction2;
					reaction2 = static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLast);
					RaceHandler::GetCar(i)->RequestRacerReaction(reaction2, 0.0f, 1);
				}
			}
		}
		if (!(racer->IsUnderAiControl() || racer->m_control == EControlType_Remote) && GetGameMode() == eGameMode_Online && Network_IsNetworkGame())
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Chao Gardener", 1, 0);
		}
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Score"), 0, 0);
		racer->HandleScoringMessage(HASH_Score_CapturechaoDeliverchao, 0, 1);
		const unsigned int character = racer->m_pRacerInfo->m_hash;
		const unsigned int shout = (RandGame.genrand_u32() & 1) != 0 ? g_ChaoScoredHashes[character] : g_ChaoScoredHashes2[character];
		Announcer::PlayAnnouncerShout(shout, 0, 1000, 2000);
		if (stats != 0 && stats->m_numChaos >= m_ScoreLimit && m_ScoreLimit != 0)
		{
			gameOver = true;
			m_chaoState = CaptureChaoState_GameOverDelay;
			m_chaoTimer = m_ScoreLimitOverDelay;
			if (!(racer->IsUnderAiControl() || racer->m_control == EControlType_Remote) && racer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Chao Down", 1, 0);
				racer->HandleScoringMessage(HASH_Score_EndingCaptruethechaoPerfectwin, 0, 1);
			}
		}
	}
	if (!gameOver)
	{
		m_chaoState = CaptureChaoState_CountDown;
		m_showCountDown = 1;
		m_chaoTimer = m_SpawnDelay;
	}
	m_timeSinceSpawn = -1.0f;
	m_deposit = -1;
	m_carrier = -1;
	m_targetZoneEffect.Stop();
	if (racer != 0 && !(racer->IsUnderAiControl() || racer->m_control == EControlType_Remote))
	{
		::User* const user = racer->m_pUser;
		if (user != 0 && user->m_tutorialShown == TUTORIAL_CAPTURE_THE_CHAO_RETURN)
		{
			user->SetTutorialState(TUTORIAL_CAPTURE_THE_CHAO_RETURN, 1);
		}
	}
	Race_GameTypeBase::ShowGlobalText(ToolSceneManager()->GetTextString(Hash("HUD_OVERLAY_SCENE"), Hash("CHAO_SCORED")), g_k_TEXT_DISPLAY_TIME, 0, 0);
}

void Race_GameTypeCaptureChao::OnNetMessage_RaceModeComplex(NetMessage_RaceModeComplex* message)
{
	switch (message->m_kind)
	{
	case NetMessage_RaceModeComplex::kComplex_ChaoDropped:
	{
		SlSimdMath::SlVector4 point;
		float speed = 0.0f;
		int racer = -1;
		message->GetChaoDropped(point, speed, racer);
		Drop(speed, point, racer);
		break;
	}
	case NetMessage_RaceModeComplex::kComplex_ChaoTransferred:
	{
		int from = -1;
		int to = -1;
		message->GetChaoTransferred(from, to);
		Transfer(from, to);
		break;
	}
	}
}

void Race_GameTypeCaptureChao::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		Completed(racer);
		break;
	case kEvent_Spawn:
	case kEvent_Respawn:
		Spawn(value);
		break;
	case kEvent_Collect:
		Collect(racer, value, 0);
		break;
	case kEvent_Deposit:
		Deposit(racer, value);
		break;
	case kEvent_RequestCollect:
		if ((!Network_IsNetworkGame() || Network_AmIHost()) &&
			(m_chaoState == CaptureChaoState_OnFloor || m_chaoState == CaptureChaoState_Dropping))
		{
			SendNetMessage_RaceModeEvent(racer, kEvent_Collect, value, 1);
		}
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

namespace
{
	// kept: the qsort callback (the same as Race_GameTypeBattle's): the finisher order by current race
	// position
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

// 0x007A3EC0 folded into Race_GameTypeBattle::SortFinalPositions on PC (identical code)
void Race_GameTypeCaptureChao::SortFinalPositions(Finisher* finishers, int count)
{
	if (RaceHandler::m_eGameResult == 0)
	{
		qsort(finishers, static_cast<size_t>(count), 8, CompareFinishers);
	}
}
