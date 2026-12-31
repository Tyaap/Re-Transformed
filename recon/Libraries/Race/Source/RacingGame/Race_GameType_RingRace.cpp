#include "Race_GameType_RingRace.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/GameManager.h"
#include "NovicePilotsAid.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Track.h"
#include "Libraries/Race/Source/TrackManager.h"
#include "Libraries/Race/Source/WTEventInfo.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "RingRaceTypes.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GenHashTable_TextHashes.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "GameAudioManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeTArray.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SlCore/Common/SlColourf.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "CameoObject.h"
#include "eRaceModeEvent.h"
#include "WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <math.h>
#include <malloc.h>
#include <stdlib.h>

class RacePosition;

namespace
{
	// Guessed: the names.
	enum
	{
		kIcon_Ring = HASH_HUD_Map_Gate_tga,
		kIcon_TimeGate = DESC_Cyan_Ring
	};
}

// the trailing members (from the checkpoint radius on) are left to zero
RingRaceSetup Race_GameTypeRingRace::m_Setup = { 10.0f, 50, 5, 15.0f };  // 0x00B89CF8

static const char* SetupSpreadsheetRR = "GameData\\RingRace_Tuning.dat"; // 0x00B89D50
const char* RingRaceSounds = "RingRace.bnk";  // 0x00B89D54

// the qsort callback of the checkpoints: along the track
static int __cdecl SortRingsByDist(const void* a, const void* b)  // 0x006EFEB0 folded with SortDistances on PC
{
	const RingRace_Ring* const first = static_cast<const RingRace_Ring*>(a);
	const RingRace_Ring* const second = static_cast<const RingRace_Ring*>(b);
	if (first->m_trackDist > second->m_trackDist)
	{
		return 1;
	}
	if (first->m_trackDist < second->m_trackDist)
	{
		return -1;
	}
	return 0;
}

void Race_GameTypeRingRace::PopulateSetup(ExcelData* data, const char* sheet, unsigned int index)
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
	m_Setup.m_ringCombo = column->GetInt("Ring_Combo", 0);
	m_Setup.m_ringRadius = column->GetFloat("Ring_Radius", 0.0f);
	m_Setup.m_initialTime = column->GetInt("Initial_Time", 0);
	m_Setup.m_missPenalty = column->GetFloat("Miss_Penalty", 0.0f);
	m_Setup.m_checkpointRadius = column->GetFloat("Checkpoint_Radius", 0.0f);
	m_Setup.m_checkpointTimeAdd = column->GetFloat("Checkpoint_TimeAdd", 0.0f);
	for (int i = 0; i < 16; ++i)
	{
		char name[32];
		sprintf_s(name, sizeof(name), "Checkpoint_Rings_%d", i + 1);
		m_Setup.m_checkpointRings[i] = column->GetInt(name, 0);
	}
}

void Race_GameTypeRingRace::Init()
{
	m_pRings = 0;
	m_numRings = 0;
	m_numCheckpoints = 0;
	Reset();
}

void Race_GameTypeRingRace::ShowCheckPointCount(unsigned int racerIndex)
{
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0 && racer->m_view != Racer::kNoView && racer->m_control != EControlType_AI &&
			racer->m_control != EControlType_RemoteAI)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, racer->m_view, 0, 0);
		HUD::MsgParam value(0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PURSUIT_ICON_SHOW, racer->m_view,
			&value, 1);
	}
}

void Race_GameTypeRingRace::UpdateCheckPointCount(unsigned int racerIndex)
{
	HUD::MsgParam label(static_cast<int>(Hash("CHECKPOINTS")));
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0 && racer->m_view != Racer::kNoView && racer->m_control != EControlType_AI &&
			racer->m_control != EControlType_RemoteAI)
	{
		const HUD::MsgParam remaining((m_numCheckpoints - m_checkpointsPassed[racerIndex] + 1));
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, racer->m_view,
			&remaining, 1);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, racer->m_view,
			&label, 1);
	}
}

void Race_GameTypeRingRace::UpdateCurrentPositions(RacePosition* positions)
{
	Race_GameTypeTrackBase::UpdateCurrentPositions(positions);
}

// 0x00768710
int Race_GameTypeRingRace::EnableGameNodes(unsigned int enable)
{
	return Race_GameTypeBase::EnableGameNodes(enable) != 0;
}

void Race_GameTypeRingRace::RaceEventInterface(int racerIndex, int event, int param, void*)
{
	if (RaceHandler::GetCar(racerIndex) != 0 && event == kRaceEvent_LapDone)
	{
		SendNetMessage_RaceModeEvent(racerIndex, eRaceModeEvent_Finished, param, 0);
	}
}

void Race_GameTypeRingRace::UpdateGameOverCheck()
{
	if (static_cast<char>(m_runState) != kGameTypeState_Running || m_gameOverSent != 0)
	{
		return;
	}

	// over when no human player is left in
	int playersLeft = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & status_Eliminated) == 0 &&
			racer->m_control != EControlType_AI &&
			racer->m_control != EControlType_RemoteAI)
		{
			playersLeft = 1;
		}
	}
	if (playersLeft != 0)
	{
		return;
	}
	SendNetMessage_RaceModeEvent(0, eRaceModeEvent_GameWon, 0, 0);
}

unsigned int Race_GameTypeRingRace::Succeeded(int racerIndex)
{
	if (GameManager::m_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racerIndex == -1)
	{
		return m_succeeded;
	}
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		return (racer->m_statusController.m_activeStatusMask & status_Eliminated) == 0;
	}
	return 0;
}

unsigned int Race_GameTypeRingRace::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	if (m_numRings == 0)
	{
		return count;
	}

	// the next five rings of this view
	for (int ahead = 0; ahead < 5; ++ahead)
	{
		const int ring = m_nextRing[view] + ahead;
		const int numRings = m_numRings;
		if (ring < numRings && count < maxItems)
		{
			const bool timeGate = m_pRings[ring].m_checkpoint != 0 || ring == numRings - 1;
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			item.m_position = m_pRings[ring].m_matrix.row[3];
			item.m_icon = timeGate ? kIcon_TimeGate : kIcon_Ring;
			++count;
		}
	}
	return count;
}

void Race_GameTypeRingRace::RacerFinished(int racerIndex)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0 && (racer->m_statusController.m_activeStatusMask & status_Eliminated) == 0 &&
		(racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote))
	{
		racer->m_pGhostLine->m_requested = 0;
		racer->m_pRacerStats->m_finished = 1;
		m_succeeded = 1;

		if (m_ringsPassed[racerIndex] >= m_numRings - 1)
		{
			const TrackInfo* const trackInfo = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo;
			if (trackInfo != 0 && trackInfo->m_nameHash == HASH_nights && racer->m_pUser != 0 &&
				(racer->m_pRacerInfo->m_hash == Hash("reala") ||
					racer->m_pRacerInfo->m_hash == Hash("nights")))
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Link Chain", 1, 0);
			}
		}
	}
	if (static_cast<unsigned int>(racerIndex) < sizeof(m_racerTimer) / sizeof(m_racerTimer[0]))  // not in the original: the test
	{
		m_racerTimer[racerIndex] = 0.0f;
	}
}

void Race_GameTypeRingRace::RacerEliminated(int racerIndex)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	PlayerEliminated(static_cast<unsigned int>(racerIndex), eFinishReason_TimeOver);
	// not in the original: the null test
	if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
	{
		racer->m_pGhostLine->m_requested = 0;
	}
}

void Race_GameTypeRingRace::AddRing(int index, float distance, NavRacingLineLocation* at)
{
	Racer* const car = (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0) ? 0 : RaceHandler::m_ppCar[0];
	const unsigned int mode = static_cast<unsigned int>(car != 0 ? car->m_driveMode : eDriveMode_Car);  // not in the original: the null test
	NavRacingLineTracker* const start = RaceHandler::m_pTrack->GetStartlineLocation(mode, 0);
	NavRacingLineLocation location;
	float offset = 0.0f;
	if (0 < index && index < m_numRings - 1)
	{
		const float startDistance = RaceHandler::m_pTrack->GetStartlineTrackDist(mode, 0);
		const float length = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
		if (length * 0.5f < startDistance)
		{
			distance = (length - startDistance) + distance;
		}
		else
		{
			distance = distance - startDistance;
		}
	}
	SlSimdMath::SlVector4 point;
	if (at == 0)
	{
		point = start->GetPointDownRacingLine(distance, &location, &offset, 0, 0);
	}
	else
	{
		location = *at;
		point = location.GetPointDownRacingLine(0.0f, 0, 0);
	}
	m_pRings[index].m_trackDist = location.GetTrackDist();
	SlSimdMath::SlVector4 cross;
	location.GetTrackUp(&cross);
	SlSimdMath::SlVector4 direction;
	location.GetTrackDir(&direction);
	(-SlSimdMath::SlVec(direction)).Store(direction);
	AlignToDir(direction, cross, g_SlVector4_YAxis, m_pRings[index].m_matrix);
	m_pRings[index].m_matrix.row[3] = point;
}

// StartSetupLoad reloads the tuning file and loads the sound bank.
void Race_GameTypeRingRace::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheetRR));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(RingRaceSounds), eResourceType_SoundBank, false);
}

// SetupLoadInit reads the tuning sheet the front end asks for (else the world tour event's sheet,
// else "AfterBurner_RR_Tuning") for the selected difficulty and resets the mode.
void Race_GameTypeRingRace::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheetRR));
	if (data == 0)
	{
		return;
	}
	excel.Load(data);
	const int difficulty = GameManager::m_GameConfig.m_difficulty;
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "AfterBurner_RR_Tuning";
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
	}
	PopulateSetup(&excel, sheet, difficulty);
	Reset();
}

void Race_GameTypeRingRace::RingTest(int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	const int heading = m_nextRing[racerIndex];
	const RingRace_Ring& ring = m_pRings[heading];
	if (racer->IsUnderAiControl())
	{
		return;
	}
	const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
	float radius = m_Setup.m_ringRadius;
	const SlSimdMath::SlVec offset = SlSimdMath::SlVec(position) - SlSimdMath::SlVec(ring.m_matrix.row[3]);
	if (ring.m_checkpoint != 0 || heading == 0 || heading == m_numRings - 1)
	{
		radius = m_Setup.m_checkpointRadius;
	}
	const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
	float& timer = m_racerTimer[racerIndex];
	if (!(distance > radius))
	{
		++m_ringsPassed[racerIndex];
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
		{
			const float pitch = (static_cast<float>(m_combo[racerIndex]) / static_cast<float>(m_Setup.m_ringCombo) + 1.0f) * 0.5f;
			RaceHandler::m_pWorld->m_pAudioManager->Set2DParameter(SlAudio_Wwise::GetIDFromString("RingRace_Score"), pitch, 0);    // the world's audio manager
			SlStringT<char> sound;
			sound = "Play_RR_Ring_Pass";
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
		}
		if (ring.m_checkpoint != 0)
		{
			SceneManager* const scenes = GetSceneManager();
			const char* const text = scenes->GetTextString(HASH_HUD_1PLAYER_P1, HASH_CHECKPOINT);
			Race_GameTypeBase::ShowMessageText(text, 1.0f, racerIndex, 0, 0, 1);
			timer = timer + m_Setup.m_checkpointTimeAdd;
			Announcer::PlayAnnouncerShout(HASH_Race_Checkpoint, 1, 0, 2000);
		}
		racer->HandleScoringMessage(HASH_Score_RingraceCleared, 0, 1);
		Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory == 0)
		{
			return;
		}
		if (inventory->IsHoldingWeapon(kWPN_BOOST) == 0)
		{
			if (m_combo[racerIndex] < m_Setup.m_ringCombo)
			{
				m_combo[racerIndex] = m_combo[racerIndex] + 1;
				if (m_combo[racerIndex] == m_Setup.m_ringCombo)
				{
					m_combo[racerIndex] = 0;
					if (inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 1) != 0)
					{
						const char* const text = GetSceneManager()->GetTextString(HASH_HUD_1PLAYER_P1, HASH_BOOST_ADDED);
						Race_GameTypeBase::ShowMessageText(text, 1.0f, racerIndex, 0, 0, 1);
					}
				}
			}
			return;
		}
		m_combo[racerIndex] = 0;
		return;
	}
	timer = timer - m_Setup.m_missPenalty;
	if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
	{
		SlStringT<char> sound;
		sound = "Play_RR_LifeLost";
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
	}
	if (timer <= 0.0f)
	{
		m_combo[racerIndex] = 0;
		timer = 0.0001f;
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_FLASH, racer->m_view, 0, 0);
	const char* const text = GetSceneManager()->GetTextString(HASH_HUD_1PLAYER_P1, HASH_RING_MISSED);
	Race_GameTypeBase::ShowMessageText(text, 1.0f, racerIndex, 0, 0, 1);
	racer->RequestRacerReaction(HASH_React_FailedStunt, 0.0f, 1);
	Announcer::PlayAnnouncerShout(HASH_RingRace_Missed, 1, 0, 2000);
	m_combo[racerIndex] = 0;
}

void Race_GameTypeRingRace::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case eRaceModeEvent_GameWon:
		m_gameOverSent = 1;
		break;
	case eRaceModeEvent_Eliminated:
		RacerEliminated(racerIndex);
		break;
	case eRaceModeEvent_Finished:
		RacerFinished(racerIndex);
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}

// CreateRings: the rings between two placed ones spread evenly over the track distance between them (past the start
// line when the second lies behind the first: plus the start line location's line length, for the first car's vehicle
// mode). Reset: the base reset, the race flags cleared (with one set), every ring node hidden (flag 1 off) and each
// player's progress cleared and timer set to the initial time.
void Race_GameTypeRingRace::CreateRings(int first, int last)
{
	const float from = m_pRings[first].m_trackDist;
	float to = m_pRings[last].m_trackDist;
	if (to < from + 1.0f)
	{
		Racer* const car = (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace < 1) ? 0 : RaceHandler::m_ppCar[0];
		const NavRacingLineTracker* const start = RaceHandler::m_pTrack->GetStartlineLocation(
			static_cast<unsigned int>(car != 0 ? car->m_driveMode : eDriveMode_Car), 0);  // not in the original: the null test
		to = start->m_location.m_pLine->m_length + to;
	}
	const int gap = last - first;
	if (1 < gap)
	{
		const float span = to - from;
		for (int i = first + 1; i < last; ++i)
		{
			AddRing(i, static_cast<float>(i - first) * span / static_cast<float>(gap) + from, 0);
		}
	}
}

Race_GameTypeRingRace::Race_GameTypeRingRace()
{
}

// Every player's rings and gates leave the graph, and the ring table is freed.
Race_GameTypeRingRace::~Race_GameTypeRingRace()
{
	for (int ring = 0; ring < 4; ++ring)
	{
		for (int j = 0; j < 5; ++j)
		{
			if (m_ringNodes[ring * 5 + j].Get() != 0)
			{
				m_ringNodes[ring * 5 + j]->RemoveFromGraph(1);
			}
			m_ringNodes[ring * 5 + j] = static_cast<SeInstanceEntityNode*>(0);
		}
		if (m_checkpointGates[ring].Get() != 0)
		{
			m_checkpointGates[ring]->RemoveFromGraph(1);
		}
		m_checkpointGates[ring] = static_cast<SeInstanceEntityNode*>(0);
		if (m_startLines[ring].Get() != 0)
		{
			m_startLines[ring]->RemoveFromGraph(1);
		}
		m_startLines[ring] = static_cast<SeInstanceEntityNode*>(0);
		if (m_finishGates[ring].Get() != 0)
		{
			m_finishGates[ring]->RemoveFromGraph(1);
		}
		m_finishGates[ring] = static_cast<SeInstanceEntityNode*>(0);
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(m_pRings, 1);
	m_pRings = 0;
}

void Race_GameTypeRingRace::Reset()
{
	Race_GameTypeBase::Reset();
	m_succeeded = 0;
	m_checkpointCountShown = 0;
	m_gameOverSent = 0;
	m_resetPending = 1;
	for (int ring = 0; ring < 4; ++ring)
	{
		for (int j = 0; j < 5; ++j)
		{
			if (m_ringNodes[ring * 5 + j].Get() != 0)
			{
				m_ringNodes[ring * 5 + j].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
		if (m_checkpointGates[ring].Get() != 0)
		{
			m_checkpointGates[ring].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (m_startLines[ring].Get() != 0)
		{
			m_startLines[ring].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (m_finishGates[ring].Get() != 0)
		{
			m_finishGates[ring].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		m_ringBlend[ring] = 0.0f;
		m_ringsPassed[ring] = 0;
		m_racerTimer[ring] = static_cast<float>(m_Setup.m_initialTime);
	}
}

// a ring model placed at the ring a player is heading for (plus an index ahead):
// the ring's matrix into the node (flagged moved; the initial copy kept in edit mode), scaled by
// the ring radius over 19 (the checkpoint radius over 10 for checkpoints and the first and last
// rings), times the player's blend for the fifth ring ahead; the position row is kept.
void Race_GameTypeRingRace::RingScale(SePtr<SeInstanceEntityNode> model, int racerIndex, int ahead)
{
	using namespace SlSimdMath;
	SeInstanceEntityNode* const node = model.Get();
	const int index = m_nextRing[racerIndex] + ahead;
	CopyMatrix(node->m_local, m_pRings[index].m_matrix);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		CopyMatrix(node->m_initialMatrix, node->m_local);
	}
	float scale = m_Setup.m_ringRadius / 19.0f;
	if (m_pRings[index].m_checkpoint != 0 || index == 0 || index == m_numRings - 1)
	{
		scale = m_Setup.m_checkpointRadius / 10.0f;
	}
	if (ahead == 4)
	{
		scale = m_ringBlend[racerIndex] * scale;
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	// the scale matrix times the ring's
	SlMatrix4& m = node->m_local;
	MultiplyN(SlMatN(SlVec(scale, 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale, 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale, 0.0f),
		SlVec(cWAxis)),
		m)
		.Store(m);
}

// Every racer's ring progress is cleared. Each player (not AI or remote) gets its ring timer reset to -500, its racing line
// fixed to the current one and its ghost line requested. Then for each of the four players the ring nodes (twenty, and
// three more per ring: the checkpoint gate, start line and finish gate) are made visible (flag 1) and shown only in that
// player's own viewport (its render mask), and its HUD health bar is hidden. The reset pending flag is cleared.
void Race_GameTypeRingRace::ResetActual()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		m_nextRing[i] = 0;
		m_combo[i] = 0;
		m_checkpointsPassed[i] = 0;
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
		{
			(racer)->m_ringTimer = -500.0f;
			racer->m_lineTracker.SetFixedRacingLine(racer->m_lineTracker.m_location.m_pLine, 0xFFFFFFFF, 0);
			racer->m_pGhostLine->m_requested = 1;
		}
	}
	for (int player = 0; player < 4; ++player)
	{
		Racer* const racer = RaceHandler::GetCar(player);
		if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote))
		{
			continue;
		}
		const unsigned int mask = (racer)->m_renderMask;
		for (int ring = 0; ring < 4; ++ring)
		{
			const bool own = player == ring;
			for (int j = 0; j < 5; ++j)
			{
				if (m_ringNodes[ring * 5 + j].Get() == 0)
				{
					continue;
				}
				m_ringNodes[ring * 5 + j].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				if (mask != 0)
				{
					if (own)
					{
						m_ringNodes[ring * 5 + j].Get()->ModifyRenderMask(mask, 0, 1);
					}
					else
					{
						m_ringNodes[ring * 5 + j].Get()->ModifyRenderMask(0, mask, 1);
					}
				}
			}
			SeGraphNode* const first = m_checkpointGates[ring].Get();
			if (first != 0 && mask != 0)
			{
				if (own)
				{
					first->ModifyRenderMask(mask, 0, 1);
				}
				else
				{
					first->ModifyRenderMask(0, mask, 1);
				}
			}
			SeGraphNode* const second = m_startLines[ring].Get();
			if (second != 0 && mask != 0)
			{
				if (own)
				{
					second->ModifyRenderMask(mask, 0, 1);
				}
				else
				{
					second->ModifyRenderMask(0, mask, 1);
				}
			}
			SeGraphNode* const third = m_finishGates[ring].Get();
			if (third != 0 && mask != 0)
			{
				if (own)
				{
					third->ModifyRenderMask(mask, 0, 1);
				}
				else
				{
					third->ModifyRenderMask(0, mask, 1);
				}
			}
		}
		Racer* const car = RaceHandler::GetCar(player);
		if (car != 0 && car->m_view != Racer::kNoView && car->m_control != EControlType_AI &&
			car->m_control != EControlType_RemoteAI)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_HIDE, car->m_view, 0, 0);
		}
	}
	m_resetPending = 0;
}

// a pending reset first. Each racer in (not AI or remote, not eliminated) shows its checkpoint count the first time,
// then its timer against the initial time; a racer up to half the track past the ring it is heading for is
// tested against it (a checkpoint counts, the blend restarts, the next ring). While racing the timers run down, and a
// racer out of time is eliminated (by the host in a network game). Then for each player: the blend grows (twice the
// time step, up to 1), and the player's five ring models show the next rings (the checkpoint gate instead for a
// checkpoint; the start line and finish gate for the first and last), coloured by the add colour (the first fading in
// by the blend; other colours on the afterburner track).
void Race_GameTypeRingRace::ModeUpdate(float dt)
{
	if ((RaceHandler::m_eRaceSituation != eRaceSituation_Racing && RaceHandler::m_eRaceSituation != eRaceSituation_Countdown) || Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return;
	}
	if (m_resetPending != 0)
	{
		ResetActual();
	}
	int shown = 0;
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const float half = trackLength * 0.5f;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote) ||
			(racer->m_statusController.m_activeStatusMask & status_Eliminated) != 0)
		{
			continue;
		}
		if (racer->m_view != Racer::kNoView && RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
		{
			if (m_checkpointCountShown == 0)
			{
				ShowCheckPointCount(static_cast<unsigned int>(i));
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
				shown = 1;
			}
			else
			{
				const float timer = m_racerTimer[i];
				const float initialTime = static_cast<float>(m_Setup.m_initialTime);
				const HUD::MsgParam params[4] = { HUD::MsgParam(timer), HUD::MsgParam(initialTime), HUD::MsgParam(0),
												   HUD::MsgParam(HUD::TimerFormat_Floor) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, params, 4);
				UpdateCheckPointCount(static_cast<unsigned int>(i));
			}
		}
		if (m_nextRing[i] < m_numRings)
		{
			const float trackDist = racer->m_lineTracker.GetTrackDist();
			const float past = trackDist - m_pRings[m_nextRing[i]].m_trackDist;
			if (past >= 0.0f && past < half)
			{
				RingTest(i);
				const int next = m_nextRing[i];
				if (m_pRings[next].m_checkpoint != 0)
				{
					++m_checkpointsPassed[i];
				}
				m_ringBlend[i] = 0.0f;
				m_nextRing[i] = next + 1;
			}
		}
		if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing && m_racerTimer[i] > 0.0f)
		{
			const float left = m_racerTimer[i] - dt;
			m_racerTimer[i] = left;
			if (left <= 0.0f)
			{
				m_racerTimer[i] = 0.0f;
				if (!Network_IsNetworkGame() || Network_AmIHost())
				{
					SendNetMessage_RaceModeEvent(i, eRaceModeEvent_Eliminated, 0, 0);
				}
			}
		}
	}
	if (shown != 0)
	{
		m_checkpointCountShown = 1;
	}

	for (int player = 0; player < 4; ++player)
	{
		const Racer* const racer = RaceHandler::GetCar(player);
		if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote))
		{
			continue;
		}
		const float blend = dt + dt + m_ringBlend[player];
		m_ringBlend[player] = blend;
		if (blend > 1.0f)
		{
			m_ringBlend[player] = 1.0f;
		}
		int first = -1;
		int last = -1;
		int showFirst = 0;
		int showLast = 0;
		if (m_checkpointGates[player].Get() != 0)
		{
			m_checkpointGates[player].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		for (int j = 0; j < 5; ++j)
		{
			SePtr<SeInstanceEntityNode>& model = m_ringNodes[player * 5 + j];
			SeInstanceEntityNode* const node = model.Get();
			if (node == 0)
			{
				continue;
			}
			const int ring = m_nextRing[player] + j;
			if (ring == 0)
			{
				showFirst = 1;
				first = j;
			}
			if (ring == m_numRings - 1)
			{
				showLast = 1;
				last = j;
			}
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			if (0 < ring && ring < m_numRings - 1 &&
				(racer->m_statusController.m_activeStatusMask & status_Eliminated) == 0)
			{
				if (m_pRings[ring].m_checkpoint != 0 && m_checkpointGates[player].Get() != 0)
				{
					m_checkpointGates[player].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
					RingScale(m_checkpointGates[player], player, j);
				}
				else
				{
					model.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
					RingScale(model, player, j);
					SePtr<SeGraphNode> colourNode(model);
					SlColourfRGBA from(1.0f, 0.0f, 99.0f, 0.0f);
					SlColourfRGBA to(0.0f, 0.5f, 99.0f, 0.0f);
					const TrackInfo* const trackInfo = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo;
					if (trackInfo != 0 && trackInfo->m_nameHash == HASH_afterburner)
					{
						from = SlColourfRGBA(99.0f, 0.0f, 99.0f, 0.0f);
						to = SlColourfRGBA(99.0f, 1.0f, 0.0f, 0.0f);
					}
					if (j == 0)
					{
						from[0] -= to[0];
						from[1] -= to[1];
						from[2] -= to[2];
						from[3] -= to[3];
						const float amount = m_ringBlend[player];
						from[0] *= amount;
						from[1] *= amount;
						from[2] *= amount;
						from[3] *= amount;
						from[0] += to[0];
						from[1] += to[1];
						from[2] += to[2];
						from[3] += to[3];
						SeInstanceEntityNode::SetColourAdd(colourNode, from, 1, 1);
					}
					else
					{
						SeInstanceEntityNode::SetColourAdd(colourNode, to, 1, 1);
					}
				}
			}
			else
			{
				model.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
		SeInstanceEntityNode* const startLine = m_startLines[player].Get();
		if (startLine == 0)  // not in the original: the tests of the start line and the finish gate
		{
		}
		else if (showFirst != 0)
		{
			startLine->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			startLine->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (first != -1 && startLine != 0)
		{
			RingScale(m_startLines[player], player, first);
		}
		SeInstanceEntityNode* const finishGate = m_finishGates[player].Get();
		if (finishGate == 0)
		{
		}
		else if (showLast != 0)
		{
			finishGate->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			finishGate->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		if (last != -1 && finishGate != 0)
		{
			RingScale(m_finishGates[player], player, last);
		}
	}
}

void StartAnim(SePtr<SeInstanceEntityNode> entity)
{
	Se_TPointerArray<SeGraphNode> streams;
	SeGraphNodeFindVisitor visitor = { &streams };
	entity->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < streams.GetSize(); ++i)
	{
		const SePtr<SeInstanceAnimationStreamNode> stream(static_cast<SeInstanceAnimationStreamNode*>(streams[i]));
		if (i == 0)
		{
			stream->m_speed = 1.0f;
			stream->m_weight = 1.0f;
			stream->OnTrigger();
			stream->m_playLooped = 1;
		}
		else
		{
			stream->m_playLooped = 0;
			stream->Stop();
			stream->m_weight = 0.0f;
		}
	}
}

// The rings are placed from the first racer's start line. The checkpoints are the instances tagged
// "RingRaceCheckpoint", ordered by their distance along the track; the rings are the configured
// number before each checkpoint (and after the last), the checkpoints themselves, the start and the
// end of the track (its length). The rings between the placed ones are then filled in. Each local
// human gets five ring models (on the first five rings), a checkpoint gate, a start line (on the
// first ring) and a finish gate (on the last), all animated and hidden until the race shows them.
void Race_GameTypeRingRace::SetupRings()
{
	Racer* const first = RaceHandler::GetCar(0);
	const NavRacingLineTracker* const start = RaceHandler::m_pTrack->GetStartlineLocation(first->m_driveMode, 0);
	if (start == 0)
	{
		return;
	}
	{
		NavRacingLineTracker tracker;
		const float trackLength = start->m_location.m_pLine->m_length;
		Se_TPointerArray<SeManagedNode> checkpointNodes;
		SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTag("RingRaceCheckpoint", checkpointNodes);
		m_numCheckpoints = checkpointNodes.GetSize();
		m_numRings = 0;
		for (int i = 0; i < m_numCheckpoints + 1; ++i)
		{
			m_numRings += m_Setup.m_checkpointRings[i];
		}
		if (m_pRings != 0)
		{
			delete[] m_pRings;
		}
		m_numRings += m_numCheckpoints + 2;
		#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
		m_pRings = new RingRace_Ring[m_numRings];

		RingRace_Ring* const checkpoints = static_cast<RingRace_Ring*>(_alloca(m_numCheckpoints * sizeof(RingRace_Ring)));
		for (int i = 0; i < m_numCheckpoints; ++i)
		{
			tracker.UpdatePosition(static_cast<SeInstanceTransformNode*>(checkpointNodes[i])->m_world.row[3], 0);
			checkpoints[i].m_trackDist = tracker.GetTrackDist();
		}
		qsort(checkpoints, m_numCheckpoints, sizeof(RingRace_Ring), SortRingsByDist);
		int ring = 0;
		for (int i = 0; i < m_numCheckpoints; ++i)
		{
			ring += 1 + m_Setup.m_checkpointRings[i];
			AddRing(ring, checkpoints[i].m_trackDist, 0);
			m_pRings[ring].m_checkpoint = 1;
		}
		AddRing(0, 0.0f, 0);
		AddRing(m_numRings - 1, trackLength, 0);
		int placed = 0;
		for (int i = 0; i < m_numRings; ++i)
		{
			if (m_pRings[i].m_trackDist != 0.0f)
			{
				CreateRings(placed, i);
				placed = i;
			}
		}
	}

	SeInstanceNode* const root = RaceHandler::m_pTrack->m_pRoot.Get();
	for (int player = 0; player < 4; ++player)
	{
		Racer* const racer = RaceHandler::GetCar(player);
		if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote))
		{
			continue;
		}
		for (int j = 0; j < 5; ++j)
		{
			SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
				"assets/default/gamemodes/scenes/ringracering_entity.mb:se_entity_root_driftgate.model").Get();
			if (definition == 0)
			{
				continue;
			}
			SePtr<SeInstanceEntityNode>& node = m_ringNodes[player * 5 + j];
			node = definition->Instance(0, root, 1);
			if (node.Get() == 0)
			{
				continue;
			}
			SeInstanceTransformNode* const ringNode = node.Get();
			SlSimdMath::CopyMatrix(ringNode->m_local, m_pRings[j].m_matrix);
			ringNode->m_bLocalChanged = 1;
			ringNode->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(ringNode->m_initialMatrix, ringNode->m_local);
			}
			StartAnim(node);
			if (node.Get() != 0)
			{
				node.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
	for (int player = 0; player < 4; ++player)
	{
		Racer* const racer = RaceHandler::GetCar(player);
		if (racer == 0 || (racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote))
		{
			continue;
		}
		SeDefinitionNode* definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
			"assets/default/gamemodes/scenes/checkpointgate_entity.mb:se_entity_checkpointgate.model").Get();
		if (definition != 0)
		{
			m_checkpointGates[player] = definition->Instance(0, root, 1);
			if (m_checkpointGates[player].Get() != 0)
			{
				StartAnim(m_checkpointGates[player]);
				if (m_checkpointGates[player].Get() != 0)
				{
					m_checkpointGates[player].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
		}
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
			"assets/default/gamemodes/scenes/startline_entity.mb:se_entity_startline.model").Get();
		if (definition != 0)
		{
			m_startLines[player] = definition->Instance(0, root, 1);
			if (m_startLines[player].Get() != 0)
			{
				SeInstanceTransformNode* const ringNode = m_startLines[player].Get();
				SlSimdMath::CopyMatrix(ringNode->m_local, m_pRings[0].m_matrix);
				ringNode->m_bLocalChanged = 1;
				ringNode->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(ringNode->m_initialMatrix, ringNode->m_local);
				}
				StartAnim(m_startLines[player]);
				if (m_startLines[player].Get() != 0)
				{
					m_startLines[player].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
		}
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(
			"assets/default/gamemodes/scenes/finishgate_entity.mb:se_entity_finishgate.model").Get();
		if (definition != 0)
		{
			m_finishGates[player] = definition->Instance(0, root, 1);
			if (m_finishGates[player].Get() != 0)
			{
				SeInstanceTransformNode* const ringNode = m_finishGates[player].Get();
				SlSimdMath::CopyMatrix(ringNode->m_local, m_pRings[m_numRings - 1].m_matrix);
				ringNode->m_bLocalChanged = 1;
				ringNode->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(ringNode->m_initialMatrix, ringNode->m_local);
				}
				StartAnim(m_finishGates[player]);
				if (m_finishGates[player].Get() != 0)
				{
					m_finishGates[player].Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				}
			}
		}
	}
}

void Race_GameTypeRingRace::LoadedInit()
{
	Race_GameTypeBase::LoadedInit();
	SetupRings();
}

// nothing to write on PC
void Race_GameTypeRingRace::SerialiseModeXmlData(SlXMLAttribute*, unsigned int)
{
}
