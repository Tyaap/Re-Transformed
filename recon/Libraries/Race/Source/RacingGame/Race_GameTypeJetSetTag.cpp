#include "ArenaObject.inl"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "RaceHandler.h"
#include "Race_GameTypeJetSetTag.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerLives.h"
#include "RacerNavMarker.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include <math.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "SlInput/Common/SlGamepad.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include <stdio.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The Jet Set Radio "tag" arena mode: racers pick up a spray can and carry it to a graffiti spot; racer 0 is the
// police car that chases the carrier. Two arrays of arena objects (0x1A0 bytes apart, each with its own count),
// the racer carrying the can and its can, the tags needed to win, and the police timers with the can last knocked
// loose.

namespace
{
	const float kHeightWeight = 10.0f;

	const float kTaggedAlpha = 0.8f;

	const double kCanSpinRate = 3.0;
	const float kFarAway = 1.0e8f;
	const double kTagDistanceSquared = 100.0;
	const double kPickUpDistanceSquared = 25.0;
	const float kPoliceTimerFull = 10.0f;
	const float kPoliceTimerStop = 11.0f;

	const float kCanScale = 1.0f;
	const float kGraffitiScale = 5.0f;
	const float kMarkerScale = 2.0f;
	const float kLightsScale = 0.25f;

	const unsigned int kMaxSpawns = 8;
}
// The nav markers. A tagger's marker shows the nearest other racer (height counted ten times)
// with an exclamation mark when one is within 25 m (squared 625); otherwise it points at the carried can's tag
// position with the graffiti icon while someone carries it, else it is off. A policeman's marker follows racer 0
// with the racer's big icon while someone carries the can. Each marker is drawn only in the racer's own viewports
// (its render mask).

float g_JetSetTag_WarningDistanceSquared = 625.0f;                            // 0x00B88F60  (625)

static const char* SetupSpreadsheet = "GameData\\JetSetTag_Tuning.dat"; // 0x00B88F40  "GameData\\JetSetTag_Tuning.dat"

// The base game type's nodes (this mode's arena base adds nothing here); when enabling, the can
// spawns ("Can_spawn1".."Can_spawn8") and tag spawns ("Tag_spawn1".."Tag_spawn8") are the first
// tagged node of each name found, then the scene objects are made; either way the mode resets.

unsigned int Race_GameTypeArenaBase::Succeeded(int)
{
	return static_cast<unsigned int>(m_finished);
}

// no ranking by progress: the racers stay in index order
void Race_GameTypeJetSetTag::UpdateCurrentPositions(RacePosition* positions)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	for (int i = 0; i < numRacers; ++i)
	{
		positions[i].m_racer = i;
		positions[i].m_key = static_cast<float>(i);
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeJetSetTag::HostUpdate(float deltaTime)
{
	if (m_hostTimer > 0.0f)
	{
		m_hostTimer -= deltaTime;
	}
	for (int i = 0; i < m_numCans; ++i)
	{
		m_cans[(static_cast<unsigned int>(i))].Update();
	}
	for (int i = 0; i < m_numObjectsB; ++i)
	{
		m_objectsB[(static_cast<unsigned int>(i))].Update();
	}
}

void Race_GameTypeJetSetTag::DropSprayCan()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (m_carriedCan < 0 || m_carrier < 0)
	{
		return;
	}
	for (int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0)
		{
			{
				RacerNavMarker* const marker =
					static_cast<RacerNavMarker*>(RaceHandler::m_ppCar[i]->m_services.GetService(ServiceHash_RACERNAVMARKER));
				if (marker != 0)
				{
					marker->Disable(0xFFFFFFFF);
				}
			}
		}
	}
	m_carryDistance = 0.0f;
	m_carriedCan = -1;
	m_carryTime = 0.0f;
	m_carrier = -1;
}

void Race_GameTypeJetSetTag::UpdateGameOverCheck()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				const RacerStats* const stats = racer->m_pRacerStats;
				if (stats != 0 && static_cast<int>(stats->m_numChaos) >= m_tagsToWin)
				{
					SendNetMessage_RaceModeEvent(i, ::eRaceModeEvent_GameWon, 0, 0);
				}
			}
		}
	}
}

void Race_GameTypeJetSetTag::HUDUpdate(float dt, unsigned int)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		if (m_openPanel != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, view, 0, 0);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SHOW, racer->m_view, 0, 0);
			HUD::MsgParam label(static_cast<int>(Hash("TAGS_LEFT_AMOUNT")));
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_TEXT, racer->m_view, &label, 1);
		}
		const int difficulty = g_GameConfig.m_aiDifficulty;
		const int level = 2 < difficulty ? 0 : difficulty;
		const HUD::MsgParam clock[3] = { HUD::MsgParam(m_timeLeft), HUD::MsgParam(static_cast<float>(m_targetTimes[level][0])), HUD::MsgParam(HUD::TimerFormat_Fill) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, clock, 3);
		unsigned int style = 0x55;
		if (m_timeLeft > 30.0f)
		{
			style = 0x54;
		}
		else if (!(m_timeLeft > 5.0f) &&
			static_cast<float>(fmod(static_cast<double>(m_timeLeft), static_cast<double>(0.4f))) <= 0.2f)
		{
			style = 0x54;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(static_cast<HUD::MsgID>(style), racer->m_view, clock, 0);
		const int numTags = m_numTags;
		HUD::MsgParam left(numTags);
		for (int tag = 0; tag < numTags; ++tag)
		{
			if ((m_tagsMask & (1u << (tag & 0x1F))) != 0)
			{
				--left.m_int;
			}
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_SET_COUNT, racer->m_view, &left, 1);
	}
	if (m_openPanel != 0)
	{
		m_openPanel = 0;
	}
	switch (m_introState)
	{
	case kIntroState_Start:
	case kIntroState_Shown:
		m_introState = kIntroState_Idle;
		break;
	case kIntroState_Show:
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_view != Racer::kNoView)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
			}
		}
		m_introState = kIntroState_Shown;
		break;
	}

	switch (m_resultState)
	{
	case kResultState_Create:
	{
		m_resultTimer = 0.0f;
		const unsigned int scene = Hash("VERSUS_OVERLAY_SCREENS");
		if (!ToolSceneManager()->IsSceneCreated(scene) && !ToolSceneManager()->CreateScene(scene, true, 0))
		{
			return;
		}
		break;
	}
	case kResultState_Show:
	{
		const unsigned int to = Hash("KEYFRAME_1");
		const unsigned int from = Hash("KEYFRAME_0");
		const unsigned int result = Hash("VERSUS_OVERLAY_SCREENS\\RESULT");
		if (ToolSceneManager()->PlayObjectAnimByHash(result, from, to, PLAYBACK_LINEAR, true) != 0)
		{
			const unsigned int winner = Hash("VERSUS_OVERLAY_SCREENS\\IMAGE_WINNER");
			ToolSceneManager()->HideObject(winner, true);
			const unsigned int frame = Hash("VERSUS_OVERLAY_SCREENS\\FRAME_OUTER_3");
			ToolSceneManager()->HideObject(frame, true);
			m_resultTimer = 0.0f;
			m_resultState = kResultState_Hold;
			return;
		}
		m_resultState = kResultState_Hide;
		return;
	}
	case kResultState_Hold:
	{
		const unsigned int result = Hash("VERSUS_OVERLAY_SCREENS\\RESULT");
		if (ToolSceneManager()->IsObjectAnimFinished(result))
		{
			const float held = m_resultTimer + dt;
			m_resultTimer = held;
			if (held > 3.0f)
			{
				m_resultState = kResultState_Hide;
			}
		}
		return;
	}
	case kResultState_Hide:
	{
		const unsigned int to = Hash("KEYFRAME_0");
		const unsigned int from = Hash("KEYFRAME_1");
		const unsigned int result = Hash("VERSUS_OVERLAY_SCREENS\\RESULT");
		ToolSceneManager()->PlayObjectAnimByHash(result, from, to, PLAYBACK_LINEAR, true);
		break;
	}
	default:
		return;
	}
	m_resultState = kResultState_Idle;
}

void Race_GameTypeJetSetTag::SetCentralString(char* text)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0 && racer->m_view != Racer::kNoView)
			{
				HUD::MsgParam hash(static_cast<int>(Hash(text)));
				RaceHandler::m_pWorld->m_pHUDManager
					->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view,
						&hash, 1);
			}
		}
	}
}

void Race_GameTypeJetSetTag::UpdateBeatNavMarkers(Racer* racer, RacerNavMarker* marker)
{
	using namespace SlSimdMath;
	static const __m128 s_weights = { 1.0f, 10.0f, 1.0f, 1.0f };  // heights count ten times
	const SlVec own(racer->GetPhysPosition());
	float nearest = 9999999.0f;
	SlVector4 target;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const other = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		if (other == racer)
		{
			continue;
		}
		const SlVec position(other->GetPhysPosition());
		const SlVec delta = (position - own) * SlVec(s_weights);
		const float squared = Dot3(delta, delta).X();
		if (squared < nearest)
		{
			nearest = squared;
			target = position;
		}
	}
	if (!(nearest <= g_JetSetTag_WarningDistanceSquared))
	{
		if (m_carrier == -1)
		{
			marker->Disable(0);
		}
		else
		{
			marker->Enable(1, 0, 1);
			marker->SetTargetPosn(m_tagPosition, 0);
			marker->m_icons[0] = Hash("HUD_Map_Graffiti_Tag.tga");
		}
	}
	else
	{
		marker->Enable(0, 0, 1);
		marker->m_icons[0] = Hash("warning_indicator_exclamation_marker.tga");
		marker->SetTargetPosn(target, 0);
	}
	{
		SeGraphNode* const node = marker->m_pArrow.Get();
		if (node != 0)
		{
			const unsigned int mask = (racer)->m_renderMask;
			node->ModifyRenderMask(mask, ~mask & 0x3F, 1);
		}
	}
}

void Race_GameTypeJetSetTag::UpdatePoliceNavMarkers(Racer* racer, RacerNavMarker* marker)
{
	if (m_carrier == -1)
	{
		marker->Disable(0xFFFFFFFF);
		return;
	}
	Racer* const first = (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0) ? 0 : RaceHandler::m_ppCar[0];
	marker->Enable(1, 0xFFFFFFFF, 1);
	{
		SeGraphNode* const node = marker->m_pArrow.Get();
		if (node != 0)
		{
			const unsigned int mask = (racer)->m_renderMask;
			node->ModifyRenderMask(mask, ~mask & 0x3F, 1);
		}
	}
	marker->SetTargetPosn(first->GetPhysPosition(), 0);
	marker->m_icons[0] = static_cast<unsigned int>(racer->GetBigIconHash());
}

namespace
{
	// the object has a node.
	inline bool HasNode(const ArenaObject& object)
	{
		const SePtr<SeNodeBase > node = object.GetNode();
		return node.Get() != 0;
	}
}

// the racer in the first slot beats, the others are the police
void Race_GameTypeJetSetTag::UpdateNavMarkers(float)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < static_cast<unsigned int>(count); ++i)
	{
		Racer* racer = 0;
		if (RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace)
		{
			racer = RaceHandler::m_ppCar[i];
		}
		if (racer != 0)
		{
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (i == 0)
			{
				UpdateBeatNavMarkers(racer, marker);
			}
			else
			{
				UpdatePoliceNavMarkers(racer, marker);
			}
		}
	}
}

// only collisions with the police car (racer 0) matter
void Race_GameTypeJetSetTag::ProcessVehicleTovehicleCollision(Racer* racerA, Racer* racerB)
{
	if (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0)
	{
		return;
	}
	Racer* const police = RaceHandler::m_ppCar[0];
	if (police == 0)
	{
		return;
	}
	Racer* other;
	if (racerA == police)
	{
		other = racerB;
	}
	else if (racerB == police)
	{
		other = racerA;
	}
	else
	{
		return;
	}

	if (m_carrier != -1)
	{
		// the can is knocked loose
		m_knockedCan = m_carriedCan;
		DropSprayCan();
		m_knockedTimer = 3.0f;
		other->HandleScoringMessage(HASH_Score_JetsettagDroppedcan, 0, 1);
		{
			const GenHashTable_AnimationHashes hash = HASH_Reaction_Happy;
			other->RequestRacerReaction(hash, 0.0f, 1);
		}
		{
			const GenHashTable_AnimationHashes hash = HASH_Reaction_Sad;
			police->RequestRacerReaction(hash, 0.0f, 1);
		}
	}
	if (m_policeTimer > 10.0f)
	{
		const char lives = police->m_pRacerStats->m_lives;
		other->HandleScoringMessage(HASH_Score_JetsettagBeathit, 0, 1);
		if (lives != 0)
		{
			police->SendNetMessage_RacerEvent(0x100, -1);
			police->m_statusController.SetStatus(::status_SpinOut, 2.0f);
			{
				const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(HASH_React_AggressiveRevenge);
				other->RequestRacerReaction(hash, 0.0f, 1);
			}
			other->HandleScoringMessage(HASH_Score_EndingJetsettagEliminatebeat, 0, 1);
			m_policeTimer = 0.0f;
		}
	}
}

void Race_GameTypeJetSetTag::RaceEventInterface(int racerIndex, int event, int, void*)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	const Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0 || racer->m_control == EControlType_Remote || racer->m_control == EControlType_RemoteAI ||
		event != ::kRaceEvent_WeaponHit)
	{
		return;
	}

	const int carrier = m_carrier;
	m_carryDistance = 0.0f;
	if (carrier == -1)
	{
		return;
	}
	if (racerIndex == carrier)
	{
		Racer* const car = RaceHandler::GetCar(racerIndex);
		if (car != 0)
		{
			car->HandleScoringMessage(HASH_Score_JetsettagDroppedcan, 0, 1);
		}
		DropSprayCan();
	}
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* other = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			other = RaceHandler::m_ppCar[i];
		}
		{
			RacerNavMarker* const marker =
				static_cast<RacerNavMarker*>(other->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Disable(0xFFFFFFFF);
			}
		}
	}
}

// StartSetupLoad reloads the tuning file when it exists and loads the versus overlay scene
// (resource type 4).
void Race_GameTypeJetSetTag::StartSetupLoad()
{
	if (ResourceManager::FileExists(SlStringT<char>(SetupSpreadsheet)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	}
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>("ui\\frontend\\versus_overlay_screen\\versus_overlay_screen"),
		::eResourceType_SumoTool, false);
}

void Race_GameTypeJetSetTag::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data == 0)
	{
		return;
	}
	excel.InitHashes();
	excel.m_base = static_cast<ExcelDataHeader*>(data);
	excel.FixupData();
	Worksheet* const sheet = excel.GetWorksheet("JetSetTag_Events");
	if (sheet == 0 || sheet->m_columnCount != 4)
	{
		return;
	}
	for (int event = 0; event < 4; ++event)
	{
		Column* const column = sheet->GetColumnByIndex(event);
		if (column == 0)
		{
			continue;
		}
		int* const targets = m_targetTimes[event];
		targets[2] = column->GetInt("Beat_lives", 0);
		targets[1] = column->GetInt("Beat_speed", 0);
		targets[0] = column->GetInt("Time_limit", 0);
	}
}

// The spawn nodes of the last round go; nobody carries a can.

void Race_GameTypeJetSetTag::Init()
{
	for (unsigned int i = 0; i < 8; ++i)
	{
		SeNodeRelease::Release(m_canSpawns[i]);
	}
	m_numCans = 0;
	m_numTags = 0;
	for (unsigned int i = 0; i < 8; ++i)
	{
		SeNodeRelease::Release(m_tagSpawns[i]);
	}
	m_carrier = -1;
	m_carriedCan = -1;
}

void Race_GameTypeJetSetTag::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_Mode1:
	case ::eRaceModeEvent_Mode2:
	case ::eRaceModeEvent_Mode3:
	case ::eRaceModeEvent_Mode4:
	case ::eRaceModeEvent_Mode5:
	case ::eRaceModeEvent_Mode6:
		return;
	default:
		Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
		return;
	}
}

Race_GameTypeJetSetTag::Race_GameTypeJetSetTag()
{
	Init();
	m_resultState = kResultState_Create;
	m_introState = kIntroState_Start;
}

float Race_GameTypeJetSetTag::GetAutoReloadTimeOverride()
{
	return 0.5f;
}

// As a fresh game again, the ray out of the collision world, and the overlay's scene gone if it was created.
Race_GameTypeJetSetTag::~Race_GameTypeJetSetTag()
{
	Init();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("VERSUS_OVERLAY_SCREENS")))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("VERSUS_OVERLAY_SCREENS"));
	}
}

void Race_GameTypeJetSetTag::Reset()
{
	m_hostTimer = 0.0f;
	m_unknown3184 = 3.0f;
	m_carriedCan = -1;
	m_carrier = -1;
	m_carryTime = 0.0f;
	m_tagsToWin = RaceHandler::m_pCurrentGame->m_scoreLimit;
	m_tagsMask = 0;
	m_cansTakenMask = 0;
	SlGamepad::ms_bDisableRumble = 1;
	Race_GameTypeBase::Reset();
	m_policeTimer = 0.0f;
	m_knockedTimer = 0.0f;
	m_knockedCan = -1;
	m_openPanel = 1;
	for (int i = 0; i < m_numCans; ++i)
	{
		const ArenaObject& can = m_cans[i];
		if (HasNode(can))
		{
			{
				SlSimdMath::SlMatrix4A matrix;
				{
					const SePtr<SeNodeBase > node = can.GetNode();
					const SlSimdMath::SlMatrix4& world = static_cast<SeInstanceTransformNode*>(node.Get())->m_world;
					SlSimdMath::SlVec(world.row[0]).Store(&matrix.r0.X());
					SlSimdMath::SlVec(world.row[1]).Store(&matrix.r1.X());
					SlSimdMath::SlVec(world.row[2]).Store(&matrix.r2.X());
				}
				SlSimdMath::SlVec((static_cast<SeInstanceTransformNode*>(m_canSpawns[i].Get())->m_world.row[3])).Store(&matrix.r3.X());
				{
					const SePtr<SeNodeBase > node = can.GetNode();
					SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
					SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
					target->SignalDirty();
				}
				{
					const SePtr<SeNodeBase > node = can.GetNode();
					{
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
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
		}
	}
	for (int i = 0; i < m_numTags; ++i)
	{
		const SlSimdMath::SlVector4 position = static_cast<SeInstanceTransformNode*>(m_tagSpawns[i].Get())->m_world.row[3];
		const ArenaObject& graffiti = m_tagGraffiti[i];
		if (HasNode(graffiti))
		{
			{
				SlSimdMath::SlMatrix4A matrix;
				{
					const SePtr<SeNodeBase > node = graffiti.GetNode();
					const SlSimdMath::SlMatrix4& world = static_cast<SeInstanceTransformNode*>(node.Get())->m_world;
					SlSimdMath::SlVec(world.row[0]).Store(&matrix.r0.X());
					SlSimdMath::SlVec(world.row[1]).Store(&matrix.r1.X());
					SlSimdMath::SlVec(world.row[2]).Store(&matrix.r2.X());
				}
				SlSimdMath::SlVec(position).Store(&matrix.r3.X());
				{
					const SePtr<SeNodeBase > node = graffiti.GetNode();
					SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
					SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
					target->SignalDirty();
				}
				{
					const SePtr<SeNodeBase > node = graffiti.GetNode();
					{
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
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
			graffiti.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		const ArenaObject& marker = m_tagMarkers[i];
		if (HasNode(marker))
		{
			{
				SlSimdMath::SlMatrix4A matrix;
				{
					const SePtr<SeNodeBase > node = marker.GetNode();
					const SlSimdMath::SlMatrix4& world = static_cast<SeInstanceTransformNode*>(node.Get())->m_world;
					SlSimdMath::SlVec(world.row[0]).Store(&matrix.r0.X());
					SlSimdMath::SlVec(world.row[1]).Store(&matrix.r1.X());
					SlSimdMath::SlVec(world.row[2]).Store(&matrix.r2.X());
				}
				SlSimdMath::SlVec(position).Store(&matrix.r3.X());
				{
					const SePtr<SeNodeBase > node = marker.GetNode();
					SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
					SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
					target->SignalDirty();
				}
				{
					const SePtr<SeNodeBase > node = marker.GetNode();
					{
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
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
			marker.GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
	for (int i = 0; i < m_numCans; ++i)
	{
		const ArenaObject& can = m_cans[i];
		if (HasNode(can))
		{
			can.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
	}
	for (int i = 0; i < m_numObjectsB; ++i)
	{
		const ArenaObject& object = m_objectsB[i];
		if (HasNode(object))
		{
			object.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
	}
	const unsigned int difficulty = g_GameConfig.m_aiDifficulty;
	m_carryDistance = 0.0f;
	m_cansTakenMask = 0;
	m_tagsMask = 0;
	const int level = static_cast<int>(difficulty) >= 3 ? 0 : static_cast<int>(difficulty);
	m_carrier = -1;
	m_carriedCan = -1;
	m_lastWholeTimeLeft = 0;
	m_timeLeft = static_cast<float>(m_targetTimes[level][0]);
	const int active = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar != 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
		if (racer != 0)
		{
			ServiceList& services = racer->m_services;
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Disable(0xFFFFFFFF);
			}
			RacerLives* const lives = static_cast<RacerLives*>(services.GetService(ServiceHash_RACERLIVES));
			if (lives != 0 && lives->m_enabled != 0)
			{
				lives->m_takesDamage = 0;
			}
		}
	}
	m_policeTimer = 0.0f;
	m_knockedTimer = 0.0f;
	m_isActive = 1;
	m_knockedCan = -1;
	EnableRacerLives(m_targetTimes[level][2], 0, 4.0f);
	m_resultState = kResultState_Create;
	m_introState = kIntroState_Start;
}

// UpdateMiniMapIcons: after the base's icons, the first player's view (while nobody carries the
// spray can) shows every can still out at its spawn point; otherwise every tag
// point with a graffiti object shows the graffiti icon, dimmed (0.8) once tagged.
unsigned int Race_GameTypeJetSetTag::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maximum, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maximum, view);
	bool firstPlayer = false;
	if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 && RaceHandler::m_ppCar[0] != 0)
	{
		firstPlayer = view == RaceHandler::m_ppCar[0]->m_view;
	}
	if (items == 0)
	{
		return count;
	}
	if (firstPlayer && m_carrier < 0)
	{
		HUD::Minimap_Item* icon = items + count;
		for (int i = 0; i < m_numCans; ++i)
		{
			if ((m_cansTakenMask & (1u << i)) != 0 ||
				!HasNode(m_cans[i]))
			{
				continue;
			}
			const SeInstanceTransformNode* const spawn = static_cast<SeInstanceTransformNode*>(m_canSpawns[i].Get());
			if (count >= maximum)
			{
				break;
			}
			icon->m_shown = 1;
			icon->m_position = spawn->m_world.row[3];
			icon->m_icon = Hash("HUD_Map_Spray_Can.tga");
			++count;
			++icon;
		}
		if (m_carrier < 0)
		{
			return count;
		}
	}
	HUD::Minimap_Item* icon = items + count;
	for (int i = 0; i < m_numTags; ++i)
	{
		const ArenaObject& graffiti = m_tagGraffiti[i];
		if (!HasNode(graffiti))
		{
			continue;
		}
		const SeInstanceTransformNode* point;
		{
			const SePtr<SeNodeBase > node = graffiti.GetNode();
			point = static_cast<SeInstanceTransformNode*>(node.Get());
		}
		if (count >= maximum)
		{
			return count;
		}
		icon->m_shown = 1;
		icon->m_position = point->m_world.row[3];
		icon->m_icon = Hash("HUD_Map_Graffiti_Tag.tga");
		icon->m_alpha = (m_tagsMask & (1u << i)) != 0 ? kTaggedAlpha : 1.0f;
		++count;
		++icon;
	}
	return count;
}

void Race_GameTypeJetSetTag::ModeUpdate(float deltaTime)
{
	const int numActive = RaceHandler::m_iNumActiveRacers;
	if (!Network_IsNetworkGame() || Network_AmIHost())
	{
		HostUpdate(deltaTime);
	}
	for (int i = 0; i < m_numCans; ++i)
	{
		if (!HasNode(m_cans[i]))
		{
			continue;
		}
		SlSimdMath::SlMatrix4 matrix;
		{
			const SePtr<SeNodeBase > node = m_cans[i].GetNode();
			SlSimdMath::CopyMatrix(matrix, static_cast<SeInstanceTransformNode*>(node.Get())->m_world);
		}
		const float angle = static_cast<float>(deltaTime * kCanSpinRate);
		SlMatrix4_PreRotateY(&matrix, angle);
		{
			const SePtr<SeNodeBase > node = m_cans[i].GetNode();
			{
				SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
				SlSimdMath::CopyMatrix(target->m_local, matrix);
				target->m_bLocalChanged = 1;
				target->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
				}
			}
		}
	}
	m_carryDistance += deltaTime;
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		HUDUpdate(deltaTime, 0);
	}
	Racer* const first = (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0) ? RaceHandler::m_ppCar[0] : 0;
	const SlSimdMath::SlVec position(first->GetPhysPosition());
	float best = kFarAway;
	if (m_carrier != -1)
	{
		for (int i = 0; i < m_numTags; ++i)
		{
			if ((m_tagsMask & (1u << i)) != 0)
			{
				continue;
			}
			const ArenaObject& graffiti = m_tagGraffiti[i];
			if (HasNode(graffiti))
			{
				graffiti.GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
			SlSimdMath::SlVector4 point;
			{
				const SePtr<SeNodeBase > node = graffiti.GetNode();
				point = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
			}
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(point) - position;
			const float distanceSq = SlSimdMath::Dot3(offset, offset).X();
			const SlSimdMath::SlVec weighted = SlSimdMath::SlVec(1.0f, kHeightWeight, 1.0f, 1.0f) * offset;
			if (SlSimdMath::Dot3(weighted, weighted).X() < best)
			{
				{
					const SePtr<SeNodeBase > node = graffiti.GetNode();
					m_tagPosition = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
				}
				best = distanceSq;
			}
			if (distanceSq <= kTagDistanceSquared)
			{
				const int can = m_carriedCan;
				{
					SlSimdMath::SlMatrix4A matrix;
					{
						const SePtr<SeNodeBase > node = m_cans[can].GetNode();
						const SlSimdMath::SlVector4* const local = static_cast<SeInstanceTransformNode*>(node.Get())->m_local.row;
						SlSimdMath::SlVec(local[0]).Store(&matrix.r0.X());
						SlSimdMath::SlVec(local[1]).Store(&matrix.r1.X());
						SlSimdMath::SlVec(local[2]).Store(&matrix.r2.X());
					}
					SlSimdMath::SlVec((static_cast<SeInstanceTransformNode*>(m_canSpawns[can].Get())->m_world.row[3])).Store(&matrix.r3.X());
					{
						const SePtr<SeNodeBase > node = m_cans[can].GetNode();
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
						SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
						target->SignalDirty();
					}
					{
						const SePtr<SeNodeBase > node = m_cans[can].GetNode();
						{
							SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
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
				m_tagGraffiti[i].GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				m_tagMarkers[i].GetNode().Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
				m_tagsMask |= 1u << i;
				SetCentralString(const_cast<char*>("TAG_SPRAYED"));
				m_cansTakenMask |= 1u << m_carriedCan;
				m_introState = kIntroState_Show;
				m_cans[m_carriedCan].GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				Racer* const carrier = RaceHandler::GetCar(m_carrier);
				if (carrier != 0)
				{
					{
						const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(HASH_Reaction_HappyBig);
						carrier->RequestRacerReaction(hash, 0.0f, 1);
					}
					carrier->HandleScoringMessage(HASH_Score_JetsettagTagged, 0, 1);
				}
				for (int j = 0; j < m_numTags; ++j)
				{
					if ((m_tagsMask & (1u << j)) == 0)
					{
						break;
					}
					if (j == m_numTags - 1)
					{
						SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
					}
				}
				m_carryDistance = 0.0f;
				m_carrier = -1;
				m_carriedCan = -1;
				for (int j = 0; j < numActive; ++j)
				{
					Racer* const racer = RaceHandler::GetCar(j);
					if (racer != carrier)
					{
						{
							const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(HASH_Reaction_Sad);
							racer->RequestRacerReaction(hash, 0.0f, 1);
						}
					}
				}
				m_knockedTimer = 0.0f;
				break;
			}
		}
	}
	else
	{
		for (int i = 0; i < m_numTags; ++i)
		{
			if (HasNode(m_tagGraffiti[i]))
			{
				m_tagGraffiti[i].GetNode().Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
		for (int i = 0; i < m_numCans; ++i)
		{
			if ((m_cansTakenMask & (1u << i)) != 0)
			{
				continue;
			}
			SlSimdMath::SlVector4 point;
			{
				const SePtr<SeNodeBase > node = m_cans[i].GetNode();
				point = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
			}
			const float distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(point) - position).X();
			if (distanceSq < best)
			{
				{
					const SePtr<SeNodeBase > node = m_cans[i].GetNode();
					m_tagPosition = static_cast<SeInstanceTransformNode*>(node.Get())->m_world.row[3];
				}
				best = distanceSq;
			}
			if (distanceSq < kPickUpDistanceSquared && (!(m_knockedTimer > 0.0f) || i != m_knockedCan))
			{
				m_carrier = 0;
				if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 && RaceHandler::m_ppCar[0] != 0)
				{
					Racer* const racer = RaceHandler::m_ppCar[0];
					{
						const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(HASH_Reaction_Happy);
						racer->RequestRacerReaction(hash, 0.0f, 1);
					}
					racer->HandleScoringMessage(HASH_Score_JetsettagGotcan, 0, 1);
				}
				m_carriedCan = i;
				break;
			}
		}
	}
	for (int i = 0; i < numActive; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && i != 0)
		{
			RaceHandler::m_pWorld->m_pMiniMapManager->SetRacerDisplay(racer->m_view, 0, m_carrier == 0);
		}
	}
	if (first != 0 && first->m_view != Racer::kNoView && m_isActive != 0 && first->m_pRacerStats->m_lives < 1)
	{
		m_isActive = 0;
		SendNetMessage_RaceModeEvent(1, ::eRaceModeEvent_GameWon, 0, 0);
		EmSumoToolManager* const tools = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;
		const unsigned int player = Hash("HUD_1PLAYER_P1");
		const unsigned int text = Hash("FAILED");
		const unsigned int object = Hash("VERSUS_OVERLAY_SCREENS\\WINNER_TEXT");
		static_cast<SceneManager*>(tools->GetSceneManager())->ChangeTextObjectString(object, text, player);
		m_resultState = kResultState_Show;
	}
	const float policeTimer = m_policeTimer + deltaTime;
	m_policeTimer = policeTimer;
	if (policeTimer > kPoliceTimerFull)
	{
		m_policeTimer = kPoliceTimerStop;
	}
	if (0.0f < m_knockedTimer)
	{
		m_knockedTimer -= deltaTime;
	}
	if (0.0f <= m_timeLeft)
	{
		const float left = m_timeLeft - deltaTime;
		m_timeLeft = left;
		const unsigned int whole = static_cast<unsigned int>(left);
		if (m_lastWholeTimeLeft != whole)
		{
			m_lastWholeTimeLeft = whole;
		}
		if (left < 0.0f)
		{
			m_timeLeft = -1.0f;
			SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
			if (static_cast<int>(first->m_pRacerStats->m_lives) >= m_targetTimes[g_GameConfig.m_difficulty][2])
			{
				first->HandleScoringMessage(HASH_Score_EndingJetsettagUntouchable, 0, 1);
			}
		}
	}
	UpdateNavMarkers(deltaTime);
}

// The can being carried follows its carrier: two ahead of the racer and two above, keeping its turn.
void Race_GameTypeJetSetTag::OnPostIntegrate(float)
{
	if (m_carrier == -1 || m_carriedCan == -1)
	{
		return;
	}
	if (m_cans[m_carriedCan].GetNode().Get() == 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCar(m_carrier);
	if (racer == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 position = racer->GetPhysPosition();
	const SlSimdMath::SlVector4& heading = *racer->GetPhysHeading();
	const float kAhead = 2.0f;
	const float kAbove = 2.0f;
	SlSimdMath::SlVector4 carried;
	(SlSimdMath::SlVec(heading) * kAhead + SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, kAbove, 0.0f)) + SlSimdMath::SlVec(position)).Store(carried);
	SlSimdMath::SlMatrix4 matrix;
	{
		const SePtr<SeNodeBase > node(m_cans[m_carriedCan].GetNode());
		matrix = static_cast<SeInstanceTransformNode*>(node.Get())->m_local;
	}
	matrix.row[3] = carried;
	{
		const SePtr<SeNodeBase > node(m_cans[m_carriedCan].GetNode());
		SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_local, matrix);
		static_cast<SeInstanceTransformNode*>(node.Get())->m_bLocalChanged = 1;
		static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(node.Get())->m_local);
		}
	}
	{
		const SePtr<SeNodeBase > node(m_cans[m_carriedCan].GetNode());
		SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_world, matrix);
		static_cast<SeGraphNode*>(node.Get())->SignalDirty();
	}
}

namespace
{
	// a uniform scale of x, y and z (the size taken by reference; written out, CreateEntities folds it)
	// kept: an inline of the original (see above)
	inline SlSimdMath::SlVec UniformScale(const float& size)
	{
		return SlSimdMath::SlVec(size, size, size, 1.0f);
	}
}

void Race_GameTypeJetSetTag::CreateEntities()
{
	using namespace SlSimdMath;
	SeDefinitionNode* definition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/spraycan_entity.mb:se_entity_root_spraycan.model").Get();
	if (definition != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			for (int i = 0; i < m_numCans; ++i)
			{
				const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
				if (entity.Get() != 0)
				{
					if (HasNode(m_cans[i]))
					{
						m_cans[i].Destroy();
					}
					SlVector4 origin;
					SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(origin);
					m_cans[i].Create(this, entity, origin, 0, ArenaObject::kType_Collect, 0);
					const SlVec position(&static_cast<SeInstanceTransformNode*>(m_canSpawns[i].Get())->m_world.row[3].X());
					if (HasNode(m_cans[i]))
					{
						SlMat placement;
						{
							const SePtr<SeNodeBase > node = m_cans[i].GetNode();
							const SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
							placement = SlMat(SlVec(transform->m_world.row[0]), SlVec(transform->m_world.row[1]), SlVec(transform->m_world.row[2]),
								position);
						}
						SlVector4 scale;
						UniformScale(kCanScale).Store(&scale.X());
						const SlMat matrix = Multiply(SlMat(SlVec(scale.X(), 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale.Y(), 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale.Z(), 0.0f),
							SlVec(0.0f, 0.0f, 0.0f, scale.W())), placement);
						{
							const SePtr<SeNodeBase > node = m_cans[i].GetNode();
							SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
							matrix.Store(target->m_world);
							target->SignalDirty();
						}
						{
							const SePtr<SeNodeBase > node = m_cans[i].GetNode();
							{
								SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
								matrix.Store(target->m_local);
								target->m_bLocalChanged = 1;
								target->SignalDirty();
								if (SeNodeBase::ms_SystemIsInEditMode != 0)
								{
									SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
								}
							}
						}
					}
				}
			}
		}
	}
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			for (int i = 0; i < m_numTags; ++i)
			{
				SeDefinitionNode* const pyramid =
					SeEntityManager::ms_pSE_RTTI_SINGLETON
					->FindDefinition("assets/default/gamemodes/scenes/primpyramid_entity.mb:se_entity_root_primpyramid.model")
					.Get();
				if (pyramid != 0)
				{
					const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(pyramid->Instance(0, root, 1).Get()));
					if (entity.Get() != 0)
					{
						if (HasNode(m_tagGraffiti[i]))
						{
							m_tagGraffiti[i].Destroy();
						}
						SlVector4 origin;
						SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(origin);
						m_tagGraffiti[i].Create(this, entity, origin, 0, ArenaObject::kType_Collect, 0);
						const SlVec position(&static_cast<SeInstanceTransformNode*>(m_tagSpawns[i].Get())->m_world.row[3].X());
						if (HasNode(m_tagGraffiti[i]))
						{
							SlMat placement;
							{
								const SePtr<SeNodeBase > node = m_tagGraffiti[i].GetNode();
								const SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
								placement = SlMat(SlVec(transform->m_world.row[0]), SlVec(transform->m_world.row[1]), SlVec(transform->m_world.row[2]),
									position);
							}
							SlVector4 scale;
							UniformScale(kGraffitiScale).Store(&scale.X());
							const SlMat matrix = Multiply(SlMat(SlVec(scale.X(), 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale.Y(), 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale.Z(), 0.0f),
								SlVec(0.0f, 0.0f, 0.0f, scale.W())), placement);
							{
								const SePtr<SeNodeBase > node = m_tagGraffiti[i].GetNode();
								SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
								matrix.Store(target->m_world);
								target->SignalDirty();
							}
							{
								const SePtr<SeNodeBase > node = m_tagGraffiti[i].GetNode();
								{
									SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
									matrix.Store(target->m_local);
									target->m_bLocalChanged = 1;
									target->SignalDirty();
									if (SeNodeBase::ms_SystemIsInEditMode != 0)
									{
										SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
									}
								}
							}
						}
					}
				}
			}
		}
	}
	definition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/primsphere_entity.mb:se_entity_root_primsphere.model").Get();
	if (definition != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			for (int i = 0; i < m_numTags; ++i)
			{
				const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
				if (entity.Get() != 0)
				{
					if (HasNode(m_tagMarkers[i]))
					{
						m_tagMarkers[i].Destroy();
					}
					SlVector4 origin;
					SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(origin);
					m_tagMarkers[i].Create(this, entity, origin, 0, ArenaObject::kType_Collect, 0);
					const SlVec position(&static_cast<SeInstanceTransformNode*>(m_tagSpawns[i].Get())->m_world.row[3].X());
					if (HasNode(m_tagMarkers[i]))
					{
						SlMat placement;
						{
							const SePtr<SeNodeBase > node = m_tagGraffiti[i].GetNode();
							const SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node.Get());
							placement = SlMat(SlVec(transform->m_world.row[0]), SlVec(transform->m_world.row[1]), SlVec(transform->m_world.row[2]),
								position);
						}
						SlVector4 scale;
						UniformScale(kMarkerScale).Store(&scale.X());
						const SlMat matrix = Multiply(SlMat(SlVec(scale.X(), 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale.Y(), 0.0f, 0.0f), SlVec(0.0f, 0.0f, scale.Z(), 0.0f),
							SlVec(0.0f, 0.0f, 0.0f, scale.W())), placement);
						{
							const SePtr<SeNodeBase > node = m_tagMarkers[i].GetNode();
							SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
							matrix.Store(target->m_world);
							target->SignalDirty();
						}
						{
							const SePtr<SeNodeBase > node = m_tagMarkers[i].GetNode();
							{
								SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
								matrix.Store(target->m_local);
								target->m_bLocalChanged = 1;
								target->SignalDirty();
								if (SeNodeBase::ms_SystemIsInEditMode != 0)
								{
									SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
								}
							}
						}
					}
				}
			}
		}
	}
	definition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/policelights_entity.mb:se_entity_root_policelights.model").Get();
	if (definition != 0)
	{
		m_numObjectsB = 0;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer =
				(RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[i] : 0;
			if (racer != 0 && i != 0)
			{
				const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(
					definition->Instance(0, racer->m_models[::eVehicleType_Car].m_pEntity.Get(), 1).Get()));
				if (entity.Get() != 0)
				{
					ArenaObject& lights = m_objectsB[m_numObjectsB];
					if (HasNode(lights))
					{
						lights.Destroy();
					}
					SlVector4 offset;
					SlVec(0.0f, 1.4f, 0.0f, 1.0f).Store(offset);
					lights.Create(this, entity, offset, 0, ArenaObject::kType_Collect, 1);
					if (HasNode(lights))
					{
						SlVector4 scale;
						UniformScale(kLightsScale).Store(&scale.X());
						const SlMat matrix(SlVec(scale.X(), 0.0f, 0.0f, 0.0f), SlVec(0.0f, scale.Y(), 0.0f, 0.0f),
							SlVec(0.0f, 0.0f, scale.Z(), 0.0f), SlVec(offset));
						const SePtr<SeNodeBase > node = lights.GetNode();
						{
							SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
							matrix.Store(target->m_local);
							target->m_bLocalChanged = 1;
							target->SignalDirty();
							if (SeNodeBase::ms_SystemIsInEditMode != 0)
							{
								SlSimdMath::CopyMatrix(target->m_initialMatrix, target->m_local);
							}
						}
					}
					++m_numObjectsB;
				}
			}
		}
	}
}

int Race_GameTypeJetSetTag::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		Se_TPointerArray<SeManagedNode > found;
		m_numCans = 0;
		m_numTags = 0;
		const SeManagerBase* const tagged = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
		if (tagged != 0)
		{
			char tag[0x104];
			for (unsigned int i = 1; i <= kMaxSpawns; ++i)
			{
				sprintf_s(tag, 0x100, "Can_spawn%i", i);
				if (tagged->FindInstancesByTag(tag, found) != 0)
				{
					const SePtr<SeNodeBase > spawn(found[0]);
					m_canSpawns[m_numCans++] = spawn;
				}
			}
			for (unsigned int i = 1; i <= kMaxSpawns; ++i)
			{
				sprintf_s(tag, 0x100, "Tag_spawn%i", i);
				if (tagged->FindInstancesByTag(tag, found) != 0)
				{
					const SePtr<SeNodeBase > spawn(found[0]);
					m_tagSpawns[m_numTags++] = spawn;
				}
			}
		}
		CreateEntities();
	}
	Reset();
	return 1;
}

// 0x007A3F40 folded into Race_GameTypeBattle::GetInterestedInVehicularCollision on PC (identical code)
int Race_GameTypeJetSetTag::GetInterestedInVehicularCollision()
{
	return m_interestedInVehicularCollision != 0 && m_ghostHitTimer <= 0.0f;
}

void Race_GameTypeJetSetTag::LoadedInit()
{
	SetupLoadInit();
}
