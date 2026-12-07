#include "WTEventInfo.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/Race_GameTypeBoostChallenge.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "GenHashTableAnimationHashes.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GameConfig.h"
#include <stdlib.h>
#include "ResourceList.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "GameDatabase.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SlMemory/Common/SlMemory.h"
#include <math.h>
#include "SeCore/Common/SeClockManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SecondaryScreenManager.h"
#include "StateMachine.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "User.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "HUDInstance.h"
#include "MiniMapManager.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "DisplayListNode.h"
#include "CSizedStringGen.h"
#include "SeCore/Common/SeRTTI.h"
#include "CSizedStringGen.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_BoostChallenge_CheckpointTimes[10] = {
	15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f, 15.0f,
	15.0f, 15.0f
};  // 0x00B8B7A8
unsigned int g_BoostChallenge_num_laps = 4;                           // 0x00B8B7D0  Race_GameTypeBoostChallenge::num_laps
static unsigned int EnableCollision = 1;                    // 0x00B8B7D4

namespace
{
	// Guessed: the name.
	enum
	{
		kModeEvent_GatePassed = 4
	};

	const int kRaceEvent_TimeGate = static_cast<int>(HASH_TargetSmash);

	const unsigned int kGateIndexWord = 7;

	const unsigned int kGhostCollisionTypes = CollisionTypes_Racer | CollisionTypes_Weapon;

	const float kTeleportGrace = 2.0f;
	const float kTimerShownAfter = 10.0f;
	const float kWarningFrom = 11.0f;
	const float kUrgentFrom = 6.0f;

	struct BoostSortRecord
	{
		int finished;
		float time;
		int flag;
		float best;
		float distance;
		int racer;
	};
}

static const char* SetupSpreadsheet = "GameData\\BoostChallenge_Tuning.dat"; // 0x00B8B7D8  "GameData\\BoostChallenge_Tuning.dat"
extern const char* g_BoostChallenge_SoundBank = "BoostChallenge.bnk";                              // 0x00B8B7DC  "BoostChallenge.bnk"

// Each of the 12 players' score records (0x40 bytes each) is cleared (its flag set),
// and the three score scales that end each record's slot get the first boost's scale.
// __stdcall: the original pops its argument (ret 4)
float __stdcall BoostChallenge_GetScoreScale(unsigned int index);          // 0x007A7230

// the order of two sort records (the drift challenge sorts the same records): the finished come
// first, the lower time first; among the rest the flagged come first, the lower best first;
// otherwise the one further along the track (qsort order: 1 when a goes after b)
int __cdecl ChallengePositionCompare(const void* left, const void* right)
{
	const BoostSortRecord* const a = static_cast<const BoostSortRecord*>(left);
	const BoostSortRecord* const b = static_cast<const BoostSortRecord*>(right);
	if (a->finished != 0 && b->finished == 0)
	{
		return 1;
	}
	if (a->finished != 0 || b->finished != 0)
	{
		if (a->finished == 0)
		{
			return -1;
		}
		if (a->time < b->time)
		{
			return 1;
		}
		if (a->time > b->time)
		{
			return -1;
		}
		return 0;
	}
	if (a->flag != 0 && b->flag == 0)
	{
		return 1;
	}
	if (b->flag != 0 && a->flag == 0)
	{
		return -1;
	}
	if (b->flag != 0 && a->flag != 0)
	{
		if (a->best < b->best)
		{
			return -1;
		}
		return a->best > b->best;
	}
	if (a->distance < b->distance)
	{
		return 1;
	}
	if (a->distance > b->distance)
	{
		return -1;
	}
	return 0;
}

void Race_GameTypeBoostChallenge::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex)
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

	g_BoostChallenge_num_laps = static_cast<unsigned int>(column->GetInt("num_laps", 0));
	g_BoostChallenge_CheckpointTimes[0] = column->GetFloat("CheckpointTime_1", 0.0f);
	g_BoostChallenge_CheckpointTimes[1] = column->GetFloat("CheckpointTime_2", 0.0f);
	g_BoostChallenge_CheckpointTimes[2] = column->GetFloat("CheckpointTime_3", 0.0f);
	g_BoostChallenge_CheckpointTimes[3] = column->GetFloat("CheckpointTime_4", 0.0f);
	g_BoostChallenge_CheckpointTimes[4] = column->GetFloat("CheckpointTime_5", 0.0f);
	g_BoostChallenge_CheckpointTimes[5] = column->GetFloat("CheckpointTime_6", 0.0f);
	g_BoostChallenge_CheckpointTimes[6] = column->GetFloat("CheckpointTime_7", 0.0f);
	g_BoostChallenge_CheckpointTimes[7] = column->GetFloat("CheckpointTime_8", 0.0f);
	g_BoostChallenge_CheckpointTimes[8] = column->GetFloat("CheckpointTime_9", 0.0f);
	g_BoostChallenge_CheckpointTimes[9] = column->GetFloat("CheckpointTime_10", 0.0f);
}

void Race_GameTypeBoostChallenge::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "BoostChallenge";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SlXML::AccessBool(group, "EnableCollision", &EnableCollision, flags);
	}
}

void Race_GameTypeBoostChallenge::ResetRacers()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		RaceHandler::GetCar(i)->m_statusController.ClearStatus(::status_Eliminated);
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 1 && RaceHandler::GetCar(i)->m_view != Racer::kNoView)
		{
			HUD::MsgParam layout(2);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, RaceHandler::GetCar(i)->m_view,
				&layout, 1);
		}
	}
	HideAllEliminatedSwipes();
}

unsigned int Race_GameTypeBoostChallenge::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	const unsigned int icon = Hash("HUD_Time_Pickup_Icon.tga");

	if (items != 0)
	{
		for (unsigned int gate = 0; gate < m_markerCount; ++gate)
		{
			if (count >= maxItems)
			{
				return count;
			}
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			const SlSimdMath::SlVector4 where = m_gatePositions[gate];
			item.m_scale = 1.0f;
			item.m_position = where;
			item.m_icon = icon;
			++count;
		}
	}
	return count;
}

// EnableGameNodes: the base switches the mode's nodes; when they were switched on the mode
// notes that it has to set itself up.
int Race_GameTypeBoostChallenge::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		m_nodesEnabled = 1;
	}
	return 1;
}

void Race_GameTypeBoostChallenge::RaceEventInterface(int racerIndex, int event, int, void* data)
{
	if (RaceHandler::GetCar(racerIndex) != 0 && event == kRaceEvent_TimeGate)
	{
		const int gate = static_cast<int>(static_cast<const TriggerPhantomInstanceNode*>(data)->m_messageHashes[kGateIndexWord]);
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SendNetMessage_RaceModeEvent(racerIndex, kModeEvent_GatePassed, gate, 0);
		}
	}
}

// a boost challenge score scale (index 0..9) plus one
float __stdcall BoostChallenge_GetScoreScale(unsigned int index)
{
	if (index >= 10)
	{
		index = 9;
	}
	return g_BoostChallenge_CheckpointTimes[index] + 1.0f;
}

void Race_GameTypeBoostChallenge::GiftBoost(unsigned int racerIndex)
{
	Inventory* const inventory = static_cast<Inventory*>(
		RaceHandler::GetCar(racerIndex)->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		inventory->AddWeapon(::kWPN_BOOST, 0, 0, 0, 0);
	}
}

void Race_GameTypeBoostChallenge::UpdateLaps()
{
	BoostChallengeRecord* record = m_records;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i, ++record)
	{
		const unsigned int lap = static_cast<unsigned int>(RaceHandler::GetCar(i)->m_pRacerStats->m_currentLap);
		if (record->m_resetLap != 0)
		{
			record->m_lap = lap;
		}

		if (lap != 0 && lap > record->m_lap)
		{
			record->m_lap = lap;
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_CHIME, 0, 0, 0);
			GiftBoost(i);

			EmSumoToolManager* const tools = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;
			if (record->m_gatesPassed < g_BoostChallenge_num_laps - 1)
			{
				const unsigned int textId = Hash("BOOST_BONUS");
				const unsigned int tableId = Hash("HUD_1PLAYER_P1");
				const char* const text =
					static_cast<SceneManager*>(tools->GetSceneManager())->GetTextString(tableId, textId);
				if (text != 0)
				{
					ShowMessageText(text, 2.0f, i, 0, 0, 1);
				}
			}

			const int gateCount = m_markerCount;
			if (!Network_IsNetworkGame() || Network_AmIHost())
			{
				SendNetMessage_RaceModeEvent(i, kModeEvent_GatePassed, gateCount, 0);
			}
		}

		if (record->m_gatesPassed >= g_BoostChallenge_num_laps && (!Network_IsNetworkGame() || Network_AmIHost()))
		{
			SendNetMessage_RaceModeEvent(i, ::eRaceModeEvent_Finished, i, 0);
		}
	}
}

void Race_GameTypeBoostChallenge::ShowRoundTimer(int racerIndex)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racerIndex == -1 || racerIndex == i) && (racer != 0 && racer->m_view != Racer::kNoView &&
		racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI))
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeBoostChallenge::ShowLapTimer(int racerIndex)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racerIndex == -1 || racerIndex == i) && (racer != 0 && racer->m_view != Racer::kNoView &&
		racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI))
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeBoostChallenge::HideRoundTimer()
{
	for (int view = 0; view < RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse; ++view)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, static_cast<unsigned int>(view), 0, 0);
	}
}

void Race_GameTypeBoostChallenge::HideLapTimer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_view != Racer::kNoView &&
		racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_HIDE, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeBoostChallenge::UpdateLapTimer()
{
	unsigned int label = Hash("CHECKPOINTS");

	const BoostChallengeRecord* record = m_records;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i, ++record)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (record->m_showTimer != 0 && (racer != 0 && racer->m_view != Racer::kNoView &&
			racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI))
		{
			int remaining = static_cast<int>(g_BoostChallenge_num_laps - record->m_gatesPassed);
			if (remaining < 0)
			{
				remaining = 0;
			}
			else if (remaining == 1)
			{
				label = Hash("CHECKPOINT_FINAL");
			}

			HUD::MsgParam countParam(remaining);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, racer->m_view,
				&countParam, 1);
			HUD::MsgParam labelParam(static_cast<int>(label));
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, racer->m_view,
				&labelParam, 1);
		}
	}
}

unsigned int Race_GameTypeBoostChallenge::Succeeded(int racerIndex)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racerIndex == -1)
	{
		return m_succeeded;
	}
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		// not eliminated
		return (racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0;
	}
	return 0;
}

void Race_GameTypeBoostChallenge::UpdateGameOverCheck()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	bool stillRunning = false;
	const BoostChallengeRecord* record = m_records;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i, ++record)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_pRacerStats != 0 && record->m_eliminated == 0 && record->m_finished == 0)
		{
			stillRunning = true;
		}
	}
	if (stillRunning)
	{
		return;
	}

	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}

	if (m_gameOverSent == 0)
	{
		int anyoneFinished = 0;
		record = m_records;
		for (int i = 0; i < numRacers; ++i, ++record)
		{
			if (record->m_eliminated != 1)
			{
				anyoneFinished = 1;
			}
		}
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, anyoneFinished, 0);
		m_gameOverSent = 1;
	}
}

void Race_GameTypeBoostChallenge::Completed(int)
{
	HideRoundTimer();
	HideLapTimer();
	m_gameOverSent = 1;
}

void Race_GameTypeBoostChallenge::DoModeTutorial()
{
	ShowModeInitialTutorial(TUTORIAL_BOOST_CHALLENGE_101);
}

void Race_GameTypeBoostChallenge::UpdateCurrentPositions(RacePosition* positions)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	BoostSortRecord records[12];
	for (int i = 0; i < count; ++i)
	{
		const BoostChallengeRecord& entry = m_records[i];
		records[i].distance = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
		records[i].time = entry.m_eliminatedTime;
		records[i].best = entry.m_finishedTime;
		records[i].racer = i;
		records[i].finished = static_cast<unsigned char>(entry.m_eliminated);
		records[i].flag = static_cast<unsigned char>(entry.m_finished);
	}
	qsort(records, static_cast<size_t>(count), sizeof(BoostSortRecord), ChallengePositionCompare);
	for (int i = 0; i < count; ++i)
	{
		positions[i].m_racer = records[i].racer;
		positions[i].m_key = 100.0f - static_cast<float>(i);
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeBoostChallenge::ResetScores()
{
	for (unsigned int i = 0; i < 12; ++i)
	{
		BoostChallengeRecord& record = m_records[i];
		record.m_eliminated = 0;
		record.m_eliminatedTime = 0.0f;
		record.m_finishedTime = 0.0f;
		record.m_lap = 0;
		record.m_graceTime = 0.0f;
		record.m_attemptCount = 0;
		record.m_showTimer = 0;
		record.m_finished = 0;
		record.m_boosting = 0;
		record.m_gatesPassed = 0;
		record.m_resetLap = 1;
		for (unsigned int j = 0; j < 4; ++j)
		{
			record.m_lapGates[j] = 0;
		}
		const float scale = BoostChallenge_GetScoreScale(0);
		record.m_timeLeft = scale;
		record.m_previousTime = scale;
		record.m_timeGiven = scale;
	}
}

void Race_GameTypeBoostChallenge::EliminatePlayer(unsigned int racerIndex)
{
	m_records[racerIndex].m_eliminated = 1;
	m_records[racerIndex].m_eliminatedTime = RaceHandler::m_RaceTime.m_fTime;
	PlayerEliminated(racerIndex, ::eFinishReason_TimeOver);
	GenHashTable_AnimationHashes reaction;
	reaction = HASH_React_FinishLast;
	RaceHandler::GetCar(static_cast<int>(racerIndex))->RequestRacerReaction(reaction, 0.0f, 1);
}

void Race_GameTypeBoostChallenge::RacerFinished(unsigned int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer == 0)
	{
		return;
	}

	if (m_records[racerIndex].m_finished == 0)
	{
		SlDebugPrintfNoLevel("Adding Racer %u finisher. RacerFinished().\n", racerIndex);
		RaceHandler::AddFinisher(static_cast<int>(racerIndex), ::eFinishReason_Finished);
	}
	m_records[racerIndex].m_lap = static_cast<unsigned int>(racer->m_pRacerStats->m_currentLap);
	m_records[racerIndex].m_finished = 1;
	m_records[racerIndex].m_finishedTime = RaceHandler::m_RaceTime.m_fTime;
}

void Race_GameTypeBoostChallenge::UpdateTime()
{
	if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing || m_gameOverSent != 0)
	{
		return;
	}
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const int racers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < racers; ++i)
	{
		BoostChallengeRecord& record = m_records[i];
		Racer* const racer = RaceHandler::GetCar(i);
		if (record.m_showTimer == 0)
		{
			if (racer->m_pRacerStats != 0 && (RaceHandler::m_RaceTime.m_fTime > kTimerShownAfter || racer->m_pRacerStats->m_checkpoint == 0))
			{
				ShowRoundTimer(i);
				ShowLapTimer(i);
				record.m_showTimer = 1;
				GiftBoost(i);
			}
			if (record.m_showTimer == 0)
			{
				continue;
			}
		}
		if (record.m_eliminated != 0)
		{
			continue;
		}
		bool runDown = true;
		if (racer->IsInTeleportState(0))
		{
			record.m_graceTime = kTeleportGrace;
			runDown = false;
			record.m_graceTime -= frameTime;
		}
		else if (record.m_graceTime > 0.0f)
		{
			runDown = false;
			record.m_graceTime -= frameTime;
		}
		if (!IsPlayerBoosting(i) && runDown)
		{
			if (record.m_boosting != 0)
			{
				record.m_boosting = 0;
			}
			record.m_timeLeft -= frameTime;
			if (record.m_timeLeft < 0.0f)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_TIME_UP, 0, 0, 0);
				record.m_timeLeft = 0.0f;
				SlDebugPrintfNoLevel("Adding Racer %u finisher. UpdateTime().\n", i);
				RaceHandler::AddFinisher(i, ::eFinishReason_TimeOver);
				SendNetMessage_RaceModeEvent(i, ::eRaceModeEvent_Eliminated, 0, 0);
			}
		}
		else if (record.m_boosting == 0)
		{
			record.m_boosting = 1;
		}
	}
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != 1)
	{
		return;
	}
	const float timeLeft = m_records[0].m_timeLeft;
	const float previous = m_records[0].m_previousTime;
	m_records[0].m_previousTime = timeLeft;
	unsigned char warning;
	if (timeLeft <= kUrgentFrom)
	{
		warning = 3;
	}
	else if (timeLeft <= kWarningFrom)
	{
		warning = 2;
	}
	else
	{
		return;
	}
	if (static_cast<float>(floor(timeLeft)) == static_cast<float>(floor(previous)))
	{
		return;
	}
	if (warning == 2)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT, 0, 0, 0);
	}
	else if (warning == 3)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT_FINAL, 0, 0, 0);
	}
}

// Each racer's boost timer: where it goes and the seconds left (never less than the record's least),
// then its colour from green at a full second or more to red at none.
void Race_GameTypeBoostChallenge::UpdateRoundTimer()
{
	const BoostChallengeRecord* record = m_records;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i, ++record)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (record->m_showTimer == 0 || !(racer != 0 && racer->m_view != Racer::kNoView &&
			racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI))
		{
			continue;
		}
		const HUD::MsgParam timer[4] = { HUD::MsgParam(record->m_timeLeft), HUD::MsgParam(record->m_timeGiven), HUD::MsgParam(1), HUD::MsgParam(HUD::TimerFormat_Floor) };
		float remaining = racer->GetBoostTimeRemaining();
		if (remaining < record->m_graceTime)
		{
			remaining = record->m_graceTime;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, timer, 4);
		remaining = 1.0f < remaining ? 1.0f : remaining;
		unsigned char colour[4];
		colour[2] = 0;
		colour[3] = 0xFF;
		colour[0] = static_cast<unsigned char>(static_cast<int>((1.0f - remaining) * 255.0f));
		colour[1] = static_cast<unsigned char>(static_cast<int>(remaining * 255.0f));
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_RGB, racer->m_view, reinterpret_cast<const HUD::MsgParam*>(colour), 1);
	}
}

int Race_GameTypeBoostChallenge::GetWTCriteria(int racerIndex)
{
	const BoostChallengeRecord* const records = m_records;
	if (racerIndex != -1)
	{
		return static_cast<int>(records[racerIndex].m_gatesPassed);
	}

	// the best of the racers that are still in the event
	unsigned int best = records[0].m_gatesPassed;
	for (int i = 1; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			best <= records[i].m_gatesPassed)
		{
			best = records[i].m_gatesPassed;
		}
	}
	return static_cast<int>(best);
}

Race_GameTypeBoostChallenge::~Race_GameTypeBoostChallenge()
{
}

// StartSetupLoad reloads the tuning file and loads the sound bank.
void Race_GameTypeBoostChallenge::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(g_BoostChallenge_SoundBank), ::eResourceType_SoundBank, false);
}

// SetupLoadInit reads the world tour event's sheet (else "BoostChallenge_1_Tuning") for the
// event's difficulty and clears the scores.

void Race_GameTypeBoostChallenge::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data == 0)
	{
		return;
	}
	const char* sheet = "BoostChallenge_1_Tuning";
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
	ResetScores();
}

void Race_GameTypeBoostChallenge::ResetState()
{
	m_unknown434 = 1;
	m_setUp = 0;
	m_succeeded = 0;
	m_nodesEnabled = 0;
	m_unknown430 = 0;
	m_markerCount = 0;
	m_aliveMarker = 0x4D2;
	ResetScores();
	m_unknown42C = 0;
	m_gameOverSent = 0;
	HideRoundTimer();
	HideLapTimer();
}

// A gate counts once a lap. Passing one cheers the racer, adds the gate's time (the later gates give
// less, the tenth table entry on) to the timer, and lights the checkpoint effect on the car.

void Race_GameTypeBoostChallenge::PassTimeGate(unsigned int racerIndex, unsigned int gate)
{
	const float kEffectTime = 2.0f;
	if (m_gameOverSent != 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	unsigned int& lapGates = m_records[racerIndex].m_lapGates[racer->m_pRacerStats->m_currentLap];
	const unsigned int bit = 1u << gate;
	if ((lapGates & bit) != 0)
	{
		return;
	}
	GenHashTable_AnimationHashes reaction;
	reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st);
	RaceHandler::GetCar(static_cast<int>(racerIndex))->RequestRacerReaction(reaction, 0.0f, 1);
	racer->HandleScoringMessage(HASH_Score_BoostchallengeCheckpointPassed, 0, 1);
	Announcer::PlayAnnouncerShout(HASH_Race_Checkpoint, 1, 0, 2000);
	lapGates |= bit;
	++m_records[racerIndex].m_gatesPassed;
	const unsigned int passed = m_records[racerIndex].m_gatesPassed;
	const float timer = g_BoostChallenge_CheckpointTimes[passed < 10 ? passed : 9] + 1.0f;
	m_records[racerIndex].m_timeLeft = timer;
	m_records[racerIndex].m_previousTime = timer;
	m_records[racerIndex].m_timeGiven = timer;
	SeInstanceTransformNode* const entity = racer->GetEntity(::eVehicleType_Current);
	GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
	effect->OnInstance(entity, "SeDefinitionParticleSystem_CHECKPOINT_01", 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = kEffectTime;
	effect->m_spawnTimeEnd = kEffectTime;
	RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_TimeMarker"), 0, 0);
	RaceHandler::GetCar(static_cast<int>(racerIndex))->RequestRacerReaction(reaction, 0.0f, 1);
	m_records[racerIndex].m_resetLap = 0;
}

void Race_GameTypeBoostChallenge::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		if (value != 0)
		{
			m_succeeded = 1;
		}
		Completed(racerIndex);
		break;
	case kModeEvent_GatePassed:
		PassTimeGate(static_cast<unsigned int>(racerIndex), static_cast<unsigned int>(value));
		break;
	case ::eRaceModeEvent_Eliminated:
		EliminatePlayer(static_cast<unsigned int>(racerIndex));
		break;
	case ::eRaceModeEvent_Finished:
		RacerFinished(static_cast<unsigned int>(racerIndex));
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}

// 0x007A8620: forwards to Race_GameTypeBoostChallenge::ResetState (0x007A82A0)
void Race_GameTypeBoostChallenge::Init()
{
	this->::Race_GameTypeBoostChallenge::ResetState();
}

// 0x007686C0 folded into Race_GameTypeVersus::GetFinishedReason on PC (identical code)
void Race_GameTypeBoostChallenge::GetFinishedReason(unsigned int racerIndex, unsigned int& reason)
{
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0)
	{
		// 1 finished, 3 eliminated
		reason = ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) | 0x2000000) >> 0x19;
	}
}

void Race_GameTypeBoostChallenge::Reset()
{
	Race_GameTypeBase::Reset();
	ResetState();
}

// every trigger phantom in the "TimeGates" folder becomes a map marker: its position is kept and
// it is told its marker index
void Race_GameTypeBoostChallenge::SetupMapMarkers()
{
	// the found instance is converted twice (a node pointer, then the folder's graph node pointer)
	const SePtr<SeGraphNode> folder(SePtr<SeNodeBase>(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(FnvHashString("TimeGates"))));
	m_markerCount = 0;
	if (folder.Get() == 0)
	{
		return;
	}
	SePtr<SeGraphNode> child(folder->m_pFirstChild);
	while (child.Get() != 0)
	{
		SeGraphNode* const node = child.Get();
		if (node->IsA(TriggerPhantomInstanceNode::m_SE_RTTI))
		{
			TriggerPhantomInstanceNode* const gate = static_cast<TriggerPhantomInstanceNode*>(node);
			const unsigned int index = m_markerCount;
			m_gatePositions[index] = gate->m_local.row[3];
			gate->m_messageHashes[kGateIndexWord] = index;
			m_markerCount = index + 1;
		}
		const SePtr<SeGraphNode> next(node->m_pNextSibling);
		child = next;
	}
}

// SetGhostMode: a ghost racer's three bodies stop colliding with racers (the two collision types
// 0x10 and 0x80) and its vehicle is drawn half transparent. Off puts both back.
void Race_GameTypeBoostChallenge::SetGhostMode(unsigned int ghost)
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
		if (ghost != 0)
		{
			flags &= ~kGhostCollisionTypes;
		}
		else
		{
			flags |= kGhostCollisionTypes;
		}
		racer->m_models[::eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		flags = racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
		if (ghost != 0)
		{
			flags &= ~kGhostCollisionTypes;
		}
		else
		{
			flags |= kGhostCollisionTypes;
		}
		racer->m_models[::eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags = flags;
		flags = racer->m_models[::eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags;
		if (ghost != 0)
		{
			flags &= ~kGhostCollisionTypes;
		}
		else
		{
			flags |= kGhostCollisionTypes;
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

// the marker (0x4D2 once destroyed), then a fresh state
Race_GameTypeBoostChallenge::Race_GameTypeBoostChallenge()
{
	m_aliveMarker = 0x12345678;
	ResetState();
}

void Race_GameTypeBoostChallenge::ModeUpdate(float)
{
	if (m_setUp == 0)
	{
		SetGhostMode(EnableCollision == 0);
		SetupMapMarkers();
		ResetRacers();
		m_setUp = 1;
	}

	if (m_gameOverSent == 0 && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		UpdateTime();
		UpdateLaps();
		UpdateRoundTimer();
		UpdateLapTimer();
	}

	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}
