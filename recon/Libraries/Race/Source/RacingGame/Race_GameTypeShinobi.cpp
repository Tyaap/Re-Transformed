#include "ArenaObject.inl"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "RaceHandler.h"
#include "Race_GameTypeShinobi.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "SmsMsgParam.h"
#include <stdlib.h>
#include <string.h>
#include "GameStringHashes.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlInput/Common/SlGamepad.h"

#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "GameAudioManager.h"
#include "GameEffectParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "RacerNavMarker.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <math.h>
#include "Libraries/Race/Source/Inventory.h"
#include "WarningIndicatorService.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/JumboMapHUD.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/Race_GameTypeBattle.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/RaceDirector.h"
#include "RacerLives.h"
#include "RacerMarkerService.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SeCore/Common/SeClockManager.h"

#include "Libraries/Race/Source/GameManager.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/User.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/HUDObject_GMVersusScore.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The "capture" arena mode (a tag game: the racers that hold the bomb, bit set in the captured mask, chase the
// others; touching a free racer captures it). Free racers score for surviving, captors for each capture, by how
// many racers are still free; the point table is per difficulty. The round timer, the targeted
// racer shown on the mini map, the racer credited at the end and five capture counters are kept on the mode.
// The k* names and ScoreRow are descriptive.
// SetupGameModeUI creates the mode's second screen UI once (it knows the game type and sets up the touch screen)
// and resets it. EnableGameNodes creates the mode's entities when the nodes are switched on.
// StartSetupLoad reloads the tuning file when it exists, loads the versus overlay scene (resource type 4) and the
// sound bank (type 5) when it exists.
// SetupLoadInit reads the "Shinobi_Events" sheet of the tuning file into the per difficulty table (12 words
// each): the time limit, last man timer, Shinobi speed, score timer, the points for converting 0-3 players and for
// 4-1 players left.

class Finisher;

// the points of one difficulty: surviving while 1..4 racers hold the bomb, capturing while
// 4..1 racers are still free
struct ShinobiScoreRow
{
	int m_survive[4];   // players_converted_0..3
	int m_capture[4];   // players_left_4..1
};

// one event (difficulty) row of the Shinobi worksheet
struct ShinobiEventRow
{
	int m_timeLimit;          // +0x00 Time_limit
	int m_lastManTimer;       // +0x04 Last_man_timer
	int m_shinobiSpeed;       // +0x08 Shinobi_speed
	int m_scoreTimer;         // +0x0C Score_Timer
	ShinobiScoreRow m_scores; // +0x10
};

ShinobiEventRow g_Shinobi_EventTable[4];     // 0x00C4B1B8 (the scores at +0x10: 0x00C4B1C8)

namespace
{
	// members
	const int kMaxRacers = 5;

	const int kRaceEvent_Start = static_cast<int>(HASH_StartRace);

	const unsigned int kShinobi_NumEvents = 4;

	static const SlSimdConst::Vec4 kBurstOffset = { { 0.0f, 0.5f, 0.0f, 0.0f } };

	const int kNumBonusObjects = 12;

	static const SlSimdConst::Vec4 kAboveBomb = { { 0.0f, 3.0f, 0.0f, 0.0f } };
	static const SlSimdConst::Vec4 kAboveTarget = { { 0.0f, 2.0f, 0.0f, 0.0f } };
}

static const char* SetupSpreadsheet = "GameData\\Shinobi_Tuning.dat";   // 0x00B8A214  "GameData\\Shinobi_Tuning.dat"
extern const char* g_Shinobi_SoundBank = "Shinobi.bnk";                     // 0x00B8A218  "Shinobi.bnk"
unsigned int g_ShinobiUI_Objects[12] = {
	HASH_JUMBOMAP_PLAYER_HEAD_0, HASH_JUMBOMAP_PLAYER_HEAD_1, HASH_JUMBOMAP_PLAYER_HEAD_2, HASH_JUMBOMAP_PLAYER_HEAD_3, HASH_JUMBOMAP_PLAYER_HEAD_4, HASH_JUMBOMAP_PLAYER_HEAD_5, HASH_JUMBOMAP_PLAYER_HEAD_6, HASH_JUMBOMAP_PLAYER_HEAD_7,
	HASH_JUMBOMAP_PLAYER_HEAD_8, HASH_JUMBOMAP_PLAYER_HEAD_9, HASH_JUMBOMAP_PLAYER_HEAD_10, HASH_JUMBOMAP_PLAYER_HEAD_11
};                                // 0x00B8A21C
unsigned int g_ShinobiUI_CaughtIcon = 0xF9280FA7;                     // 0x00B8A24C
unsigned int g_ShinobiUI_TargetIcon = 0x7D65CAFC;                     // 0x00B8A250
unsigned int g_ShinobiUI_PlayerObjects[22] = {
	0x5E62E921u, 0xB0F06FF5u, 0x6B906C4Eu, 0x5C796068u, 0x3E0CBDBCu, 0xA277C67Au, 0x84704CADu, 0xA08462BEu,
	0xAEC8FEA2u, 0x741907E5u, 0x64690D5Du, 0xCBB151u, 0x1E2A2F76u, 0xEBC3D564u, 0x9C00DD5Cu, 0xF9498A9u,
	0x6597F692u, 0xBFC54A88u, 0x5470EBF8u, 0x9B2DF9B7u, 0xE6AA7011u, 0x4C486D6Au
};                          // 0x00B8A258

static int oponentId = -1;                                       // 0x00B8A210

unsigned int g_ShinobiUI_Icons[5] =
{
	Hash("JUMBOMAP\\PLAYER_HEAD_0"),
	Hash("JUMBOMAP\\PLAYER_HEAD_1"),
	Hash("JUMBOMAP\\PLAYER_HEAD_2"),
	Hash("JUMBOMAP\\PLAYER_HEAD_3"),
	Hash("JUMBOMAP\\PLAYER_HEAD_4")
};      // 0x00C4B324

unsigned int g_ShinobiUI_Background = Hash("JUMBOMAP\\PLAYER_HEAD_5");                                 // 0x00C4B2BC

void Race_GameTypeShinobi::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions == 0)
	{
		return;
	}

	// ordered by score
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			positions[i].m_racer = i;
			positions[i].m_key = static_cast<float>(racer->m_pRacerStats->m_score);
		}
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeShinobi::AddCapturePoints(unsigned int racerIndex)
{
	const unsigned int captured = m_capturedMask;
	int freeRacers = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if ((captured & (1u << i)) == 0)
		{
			++freeRacers;
		}
	}

	int points = 0;
	if (freeRacers == 1)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_capture[3];
	}
	else if (freeRacers == 2)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_capture[2];
	}
	else if (freeRacers == 3)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_capture[1];
	}
	else if (freeRacers == 4)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_capture[0];
	}
	RaceHandler::GetCar(static_cast<int>(racerIndex))->m_pRacerStats->m_score += points;
}

void Race_GameTypeShinobi::AddSurvivePoints()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	const unsigned int captured = m_capturedMask;
	int capturedRacers = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if ((captured & (1u << i)) != 0)
		{
			++capturedRacers;
		}
	}

	int points = 0;
	if (capturedRacers == 1)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_survive[0];
	}
	else if (capturedRacers == 2)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_survive[1];
	}
	else if (capturedRacers == 3)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_survive[2];
	}
	else if (capturedRacers == 4)
	{
		points = g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_scores.m_survive[3];
	}

	for (int i = 0; i < numRacers; ++i)
	{
		if ((m_capturedMask & (1u << i)) == 0)
		{
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				racer->m_pRacerStats->m_score += points;
			}
		}
	}
}

void Race_GameTypeShinobi::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
	{
		const int lastCaptor = m_lastCaptor;
		if (lastCaptor >= 0 && lastCaptor != 0)
		{
			Racer* const racer = RaceHandler::GetCar(lastCaptor);
			if (racer != 0)
			{
				racer->HandleScoringMessage(HASH_Score_EndingShinobiSolesurvivor, 0, 1);
			}
		}

		// everyone with the most captures gets the "top captor" award
		const unsigned char* const counts = m_captureCounts;
		int most = counts[0];
		for (int i = 1; i < kMaxRacers; ++i)
		{
			if (most <= counts[i])
			{
				most = counts[i];
			}
		}
		for (int i = 0; i < kMaxRacers; ++i)
		{
			if (counts[i] == most)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer != 0)
				{
					racer->HandleScoringMessage(HASH_Score_EndingShinobiMostcaptures, 0, 1);
				}
			}
		}

		const int numRacers = RaceHandler::m_iNumActiveRacers;
		for (int i = 0; i < numRacers; ++i)
		{
			RaceHandler::AddFinisher(i, ::eFinishReason_Finished);
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(HASH_JUMBOMAP);
		break;
	}

	case ::eRaceModeEvent_Mode1:
	case ::eRaceModeEvent_Mode2:
	case ::eRaceModeEvent_Mode3:
	case ::eRaceModeEvent_Mode4:
	case ::eRaceModeEvent_Mode5:
	case ::eRaceModeEvent_Mode6:
		return;

	default:
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}

void Race_GameTypeShinobi::UpdateGameOverCheck()
{
	if (m_time < 0.0f)
	{
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
}

// The final positions are sorted by score, highest first. The comparator takes two
// finishers (8 bytes, the racer index first).
namespace
{
	int __cdecl CompareFinisherScores(const void* a, const void* b)
	{
		const Racer* const first = RaceHandler::GetCar(*static_cast<const int*>(a));
		const Racer* const second = RaceHandler::GetCar(*static_cast<const int*>(b));
		return second->m_pRacerStats->m_score - first->m_pRacerStats->m_score;
	}
}

void Race_GameTypeShinobi::SortFinalPositions(Finisher* finishers, int count)
{
	qsort(finishers, count, 8, CompareFinisherScores);
}

unsigned int Race_GameTypeShinobi::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	if (items != 0)
	{
		// one icon per racer, at the racer's position
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (count >= maxItems)
			{
				return count;
			}
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				item.m_position = racer->GetPhysPosition();
			}
			++count;
		}
	}
	return count;
}

void Race_GameTypeShinobi::HUDUpdate(float dt)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		if (m_openPanel != 0 && racer->m_view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SHINOBI_SHOW, racer->m_view, 0, 0);
		}
		if (racer->m_view != Racer::kNoView)
		{
			const unsigned int mask = m_capturedMask;
			const HUD::MsgParam disk[2] = { HUD::MsgParam(static_cast<int>((mask & (1u << i)) != 0)), HUD::MsgParam(static_cast<int>(Hash("HUD_Map_Shinobi_Disk_Large.tga"))) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POWERUP_OVERRIDE_WEAPON, racer->m_view, disk, 2);
			const HUD::MsgParam leader[2] = { HUD::MsgParam(racer->m_index), HUD::MsgParam(RaceHandler::m_pRacePositions[0].m_racer) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SHINOBI_SET_IDS, racer->m_view, leader, 2);
		}
		if (m_clockOn != 0)
		{
			const int level = g_GameConfig.m_aiDifficulty & ((g_GameConfig.m_aiDifficulty >= 3) - 1);
			const HUD::MsgParam clock[4] = { HUD::MsgParam(m_time), HUD::MsgParam(static_cast<float>(g_Shinobi_EventTable[level].m_timeLimit)), HUD::MsgParam(0), HUD::MsgParam(HUD::TimerFormat_Floor | HUD::TimerFormat_HideOver30) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, clock, 4);
		}
	}
	if (m_openPanel != 0)
	{
		m_openPanel = 0;
	}
	switch (m_resultState)
	{
	case kResultState_Create:
	{
		m_resultTimer = 0.0f;
		const unsigned int scene = Hash("VERSUS_OVERLAY_SCREENS");
		if (!static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(scene) && !static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(scene, true, 0))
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
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(result, from, to, PLAYBACK_LINEAR, true) != 0)
		{
			const unsigned int winner = Hash("VERSUS_OVERLAY_SCREENS\\IMAGE_WINNER");
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(winner, true);
			const unsigned int frame = Hash("VERSUS_OVERLAY_SCREENS\\FRAME_OUTER_3");
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(frame, true);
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
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(result))
		{
			const float held = dt + m_resultTimer;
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
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(result, from, to, PLAYBACK_LINEAR, true);
		break;
	}
	default:
		return;
	}
	m_resultState = kResultState_Idle;
}

void Race_GameTypeShinobi::GetRacerMarkerEnabled(unsigned int viewer, unsigned int target, int view, unsigned int& enabled)
{
	if (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= 0 || RaceHandler::m_ppCar[0] == 0)
	{
		return;
	}

	const int racerView = static_cast<int>(RaceHandler::m_ppCar[0]->m_view);
	if (target == static_cast<unsigned int>(m_targetRacer))
	{
		enabled = 0;
		return;
	}
	// on the other views only captors see a marker, and only over free racers
	const unsigned int captured = m_capturedMask;
	if (view != racerView &&
		((captured & (1u << viewer)) == 0 || (captured & (1u << target)) != 0))
	{
		enabled = 0;
	}
}

void Race_GameTypeShinobi::SetCentralString(char* textName)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_view != Racer::kNoView)
		{
			HUD::MsgParam textHash(static_cast<int>(Hash(textName)));
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view,
				&textHash, 1);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeShinobi::ShowTargetedMessage(int racerIndex)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer == 0)
	{
		return;
	}
	const RacerInfo* const record = racer->m_pRacerInfo;
	if (record == 0)
	{
		return;
	}

	// "<character> has the bomb", by the racer's name hash
	char* message;
	if (record->m_hash == Hash("aiai"))
	{
		message = "AIAI_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("alexkidd"))
	{
		message = "ALEX_KIDD_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("amigo"))
	{
		message = "AMIGO_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("amy"))
	{
		message = "AMY_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("avatar"))
	{
		message = "AVATAR_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("bdjoe"))
	{
		message = "BD_JOE_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("beat"))
	{
		message = "BEAT_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("danicapatrick"))
	{
		message = "DANICA_PATRICK_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("eggman"))
	{
		message = "EGGMAN_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("footballmanager"))
	{
		message = "FOOTBALL_MANAGER_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("gilius"))
	{
		message = "GILIUS_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("gum"))
	{
		message = "GUM_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("knuckles"))
	{
		message = "KNUCKLES_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("meemee"))
	{
		message = "MEEMEE_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("metalsonic"))
	{
		message = "METAL_SONIC_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("mii"))
	{
		message = "MII_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("nights"))
	{
		message = "NIGHTS_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("pudding"))
	{
		message = "PUDDING_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("reala"))
	{
		message = "REALA_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("segabot"))
	{
		message = "SEGA_BOT_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("shadow"))
	{
		message = "SHADOW_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("joemusashi"))
	{
		message = "SHINOBI_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("sonic"))
	{
		message = "SONIC_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("tails"))
	{
		message = "TAILS_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("ulala"))
	{
		message = "ULALA_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("vyse"))
	{
		message = "VYSE_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("wreckitralph"))
	{
		message = "WRECK_IT_RALPH_HAS_THE_BOMB";
	}
	else if (record->m_hash == Hash("teamfortress"))
	{
		message = "TEAM_FORTRESS_HAS_THE_BOMB";
	}
	else
	{
		return;
	}
	SetCentralString(message);
}

void Race_GameTypeShinobi::GetMiniMapIconScale(int, float& scale)
{
	scale = 3.0f;
}

void Race_GameTypeShinobi::GetMiniMapTargetRacer(int, int& racerIndex)
{
	racerIndex = m_targetRacer;
}

float Race_GameTypeShinobi::GetMiniMapClipRadius()
{
	return 2.0f;
}

namespace
{
	// a bonus object's node gets a uniform scale at a position, as world and local matrix (ModeUpdate passes 0.5, the
	// timer scale).
	// Guessed: the name.
	inline void PlaceBonus(const ArenaObject& object, float scale, const SlSimdMath::SlVector4& position)
	{
		SlSimdMath::SlMatrix4A matrix;
		SlSimdMath::SlVec(scale, 0.0f, 0.0f, 0.0f).Store(&matrix.r0.X());
		SlSimdMath::SlVec(0.0f, scale, 0.0f, 0.0f).Store(&matrix.r1.X());
		SlSimdMath::SlVec(0.0f, 0.0f, scale, 0.0f).Store(&matrix.r2.X());
		SlSimdMath::SlVec(position).Store(&matrix.r3.X());
		{
			const SePtr<SeNodeBase > node = object.GetNode();
			SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
			SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
			target->SignalDirty();
		}
		{
			const SePtr<SeNodeBase > node = object.GetNode();
			SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_local, matrix.AsMatrix4());
			static_cast<SeInstanceTransformNode*>(node.Get())->m_bLocalChanged = 1;
			static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(node.Get())->m_local);
			}
		}
	}
}

void ShinobiUI::Reset()
{
	CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(0x9EA9E259);
	if (object != 0)
	{
		object->HideObject();
	}
	for (int i = 0; i < 12; ++i)
	{
		CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(g_ShinobiUI_Objects[i]);
		if (object != 0)
		{
			object->HideObject();
		}
	}
	for (int i = 0; i < 22; ++i)
	{
		CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(g_ShinobiUI_PlayerObjects[i]);
		if (object != 0)
		{
			object->HideObject();
		}
	}
}

// InitDRC: the second screen starts and shows the Shinobi scene (0x2C5A6264), the five icons
// report their touches to the UI, and the panel and both object tables start from their first
// frame (as in Reset)
void ShinobiUI::InitDRC()
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StartSumoToolScene(HASH_JUMBOMAP, 1, 0);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowScene(HASH_JUMBOMAP);
	for (unsigned int i = 0; i < 5; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(g_ShinobiUI_Icons[i], this);
	}
	CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(0x9EA9E259);
	if (object != 0)
	{
		object->HideObject();
	}
	for (int i = 0; i < 12; ++i)
	{
		CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(g_ShinobiUI_Objects[i]);
		if (object != 0)
		{
			object->HideObject();
		}
	}
	for (int i = 0; i < 22; ++i)
	{
		CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(g_ShinobiUI_PlayerObjects[i]);
		if (object != 0)
		{
			object->HideObject();
		}
	}
}

ShinobiUI::~ShinobiUI()
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StopSumoToolScene(HASH_JUMBOMAP);
	for (unsigned int i = 0; i < 5; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->RemoveTouchObjects(g_ShinobiUI_Icons[i]);
	}
}

// UpdateDRC: the mini maps of every HUD layout are hidden, the second screen's background refreshes and each racer
// after the first gets its icon on the second screen (a column 65 pixels apart from 140 down, its own icon or the
// caught icon when caught), and the current target gets the larger highlight.
// The mode's scene entities: the shinobi disk entity is instanced under the scene root once per racer object (5),
// the prim sphere once per bonus object (12) and the generic target arrow for the goal object. Each object that
// already has a node is destroyed first, then created at the origin with the new instance.
void ShinobiUI::UpdateDRC()
{
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_1PLAYER_P1\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_2PLAYER_P1\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_2PLAYER_P2\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_4PLAYER_P1\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_4PLAYER_P2\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_4PLAYER_P3\\MINI_MAP_GROUP"), true);
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash("HUD_4PLAYER_P3\\MINI_MAP_GROUP"), true);
	float y = 140.0f;
	CObjectEntry* background = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(g_ShinobiUI_Background);
	if (background != 0)
	{
		background->HideObject();
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		CObjectEntry* const icon = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(g_ShinobiUI_Icons[i]);
		if (i == 0 || icon == 0)
		{
			continue;
		}
		icon->SetOverrideType(OverrideType_Position);
		icon->SetOverrideType(OverrideType_Scale);
		icon->SetOverrideType(OverrideType_Depth);
		icon->ShowObject();
		CurrentKeyFrameState* const state = icon->GetKeyFrameState();
		if (state != 0)
		{
			state->m_x = 0.05f;
			state->m_y = y / 480.0f;
			state->m_scaleX = 1.0f;
			state->m_scaleY = 1.0f;
			state->m_z = 0.1f;
			static_cast<CTextureObject*>(icon)->SetNewTexture((m_pMode->m_capturedMask & (1u << i)) != 0 ? g_ShinobiUI_CaughtIcon : static_cast<unsigned int>(racer->GetBigIconHash()));
		}
		if (m_pMode->m_targetRacer == i)
		{
			CObjectEntry* const target = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(g_ShinobiUI_Background);
			target->SetOverrideType(OverrideType_Position);
			target->SetOverrideType(OverrideType_Scale);
			target->SetOverrideType(OverrideType_Depth);
			target->ShowObject();
			CurrentKeyFrameState* const targetState = target->GetKeyFrameState();
			if (targetState != 0)
			{
				targetState->m_x = 0.05f;
				targetState->m_y = y / 480.0f;
				targetState->m_scaleX = 1.1f;
				targetState->m_scaleY = 1.1f;
				targetState->m_z = 0.2f;
				static_cast<CTextureObject*>(target)->SetNewTexture(g_ShinobiUI_TargetIcon);
			}
		}
		y += 65.0f;
	}
}

// a press (event 1) on one of the five racer icons marks that racer
void ShinobiUI::OnTouch(unsigned int id, float, float, int event)
{
	if (event != 1)
	{
		return;
	}
	for (unsigned int i = 0; i < 5; ++i)
	{
		if (g_ShinobiUI_Icons[i] == id)
		{
			oponentId = i;
			return;
		}
	}
}

// Construction and destruction. The effects and arena objects are member arrays; the mode's extra object starts
// empty and the mode resets before the next member is set. Going, the mode resets, the versus overlay screens go,
// every active racer is enabled again and the extra object is deleted.
Race_GameTypeShinobi::Race_GameTypeShinobi()
{
	m_pUI = 0;
	static_cast<Race_GameTypeBase*>(this)->Reset();
	m_openPanel = 1;
}

Race_GameTypeShinobi::~Race_GameTypeShinobi()
{
	static_cast<Race_GameTypeBase*>(this)->Reset();
	const unsigned int overlay = Hash("VERSUS_OVERLAY_SCREENS");
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(overlay))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("VERSUS_OVERLAY_SCREENS"));
	}
	const int active = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			racer->SetEnabled(1);
		}
	}
	delete m_pUI;
	m_pUI = 0;
}

void Race_GameTypeShinobi::Reset()
{
	m_roundTimer = 0.0f;
	m_capturedMask = 0;
	m_targetRacer = -1;
	SlGamepad::ms_bDisableRumble = 1;
	Race_GameTypeBase::Reset();
	m_unknown2938 = -1;
	m_unknown293C = -1;
	m_started = 0;
	memset(m_captureCounts, 0, sizeof(m_captureCounts));
	m_openPanel = 1;
	m_clockOn = 0;
	m_resetRequest = 1;
}

void Race_GameTypeShinobi::StartSetupLoad()
{
	if (ResourceManager::FileExists(SlStringT<char>(SetupSpreadsheet)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	}
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>("ui\\frontend\\versus_overlay_screen\\versus_overlay_screen"),
		::eResourceType_SumoTool, false);
	if (ResourceManager::FileExists(SlStringT<char>(g_Shinobi_SoundBank)))
	{
		Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(g_Shinobi_SoundBank),
			::eResourceType_SoundBank, false);
	}
}

void Race_GameTypeShinobi::SetupLoadInit()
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
	Worksheet* const sheet = excel.GetWorksheet("Shinobi_Events");
	if (sheet == 0 || sheet->m_columnCount != kShinobi_NumEvents)
	{
		return;
	}
	for (int event = 0; event < static_cast<int>(kShinobi_NumEvents); ++event)
	{
		Column* const column = sheet->GetColumnByIndex(event);
		if (column == 0)
		{
			continue;
		}
		ShinobiEventRow& row = g_Shinobi_EventTable[event];
		row.m_lastManTimer = column->GetInt("Last_man_timer", 0);
		row.m_shinobiSpeed = column->GetInt("Shinobi_speed", 0);
		row.m_timeLimit = column->GetInt("Time_limit", 0);
		row.m_scoreTimer = column->GetInt("Score_Timer", 0);
		row.m_scores.m_survive[0] = column->GetInt("players_converted_0", 0);
		row.m_scores.m_survive[1] = column->GetInt("players_converted_1", 0);
		row.m_scores.m_survive[2] = column->GetInt("players_converted_2", 0);
		row.m_scores.m_survive[3] = column->GetInt("players_converted_3", 0);
		row.m_scores.m_capture[0] = column->GetInt("players_left_4", 0);
		row.m_scores.m_capture[1] = column->GetInt("players_left_3", 0);
		row.m_scores.m_capture[2] = column->GetInt("players_left_2", 0);
		row.m_scores.m_capture[3] = column->GetInt("players_left_1", 0);
	}
}

void Race_GameTypeShinobi::ActiveReset()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		GameEffectParticleSystem& burst = m_bursts[i];
		burst.Stop();
		if (*burst.GetSystem() != 0)
		{
			SeNodeBase* const node = burst.GetSystem()->Get();
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		GameEffectParticleSystem& glow = m_glows[i];
		glow.Stop();
		if (*glow.GetSystem() != 0)
		{
			SeNodeBase* const node = glow.GetSystem()->Get();
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

// MarkPlayer: a racer that is not out and not already the target becomes the target: the "targeted" message and the
// 2D sound Play_Player_Targeted.
// Each racer has two particle effects (GameEffectParticleSystem, 0xE0 bytes: the capture burst and the bomb glow);
// an active reset stops both and hides their systems' nodes.
// Capturing a racer: it stops being the target, the captor (if any) scores, it joins the captured mask, everyone is
// told, the mode's state becomes 2 and its arena object (0x1A0 bytes per racer) shows. The racer and racer 0 react and
// speak, its burst and glow restart half a metre above it with its glow timer at 2 s, and the converted sound plays; it is
// stunned for 2 s. When one racer is left free it is the last one: it is told, and the round time drops to 60 s (two or
// three racers), 45 s (four) or 30 s. With everyone captured the mode ends (race mode event 1).
// Starting the game: racer 0 holds the bomb (the captured mask is 1), the round time of the difficulty starts the
// timer (also kept on the mode), and per racer its nav marker is made and switched off and its burst and glow are
// made on its vehicle entity and stopped. Racer 0's glow starts above it. Of the five racer arena objects only
// racer 0's shows; the twelve bonus objects and the goal hide.
// After the physics: the arena object of every racer holding the bomb hovers 3 m above it and spins (three radians a
// second, SlMatrix4_PreRotateY); the goal marker is hidden, and when there is a target it hovers 2 m above the
// target, spinning, and shows only to the bomb holders and the target (the render masks of the racers).
// The mode's update. A requested reset runs ActiveReset; a player marked from outside is marked; free racers score
// each survive interval (the difficulty row's word 3).
// Per racer: the capture flag status (0x8000000) is renewed for bomb holders (who lose their weapon and point their
// nav marker at the target, showing its face), a burst timer runs out.
// During the race the HUD and the pad screen update. Once started, a bomb holder that bumped into another racer
// (racer flag 0x400) within 5 m captures it (counted for racers 1..4), and drops a bonus object where it is; every
// racer's warning indicator points at the bomb holders when it is free; at 30 s left every player is warned once;
// the bonus objects grow over half a second and then vanish.
// ShinobiUI's destructor: the second screen stops the Shinobi scene (0x2C5A6264) and drops the five touch objects.
void Race_GameTypeShinobi::MarkPlayer(int racerIndex)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[racerIndex] == 0)
	{
		return;
	}
	if ((m_capturedMask & (1u << racerIndex)) != 0 || racerIndex == m_targetRacer)
	{
		return;
	}
	m_targetRacer = racerIndex;
	ShowTargetedMessage(racerIndex);
	const SlStringT<char> sound("Play_Player_Targeted");
	RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
}

void Race_GameTypeShinobi::SetupGameModeUI(unsigned int)
{
	ShinobiUI*& ui = m_pUI;
	if (ui == 0)
	{
		ui = new ShinobiUI();
		ui->m_pMode = this;
		ui->InitDRC();
	}
	if (ui != 0)
	{
		ui->Reset();
	}
}

void Race_GameTypeShinobi::StartGame()
{
	m_roundTimer = 0.0f;
	m_capturedMask = 1;
	m_started = 1;
	const float time = static_cast<float>(g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty >= 3 ? 0 : g_GameConfig.m_aiDifficulty].m_timeLimit);
	m_lastCaptor = -1;
	InitialiseTimer(time, 0.0f, 1, 1, 10.0f);
	m_startTime = time;
	for (int i = 0; i < kMaxRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		racer->m_bumped = 0;
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker != 0)
		{
			marker->CreateObject(0);
			marker->Disable(0xFFFFFFFF);
		}
		GameEffectParticleSystem& burst = m_bursts[i];
		burst.Destroy();
		SeInstanceNode* const entity = racer->GetEntity(::eVehicleType_Current);
		burst.OnInstance(0, "ASM_JoeMusashi_explosion_PS", 0, 1);
		burst.Reparent(entity);
		burst.Stop();
		GameEffectParticleSystem& glow = m_glows[i];
		glow.Destroy();
		glow.OnInstance(0, "ASM_JoeMusashi_IP_specific_PS", 0, 1);
		glow.Reparent(entity);
		glow.Stop();
		m_burstTimers[i] = 0.0f;
	}
	const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(kBurstOffset.f);
	GameEffectParticleSystem& glow = m_glows[0];
	glow.Start(0.0f);
	glow.SetParticleSystemWorldTransform(offset, 0);
	for (int i = 0; i < kMaxRacers; ++i)
	{
		const ArenaObject& object = m_racerObjects[i];
		if (object.GetNode().Get() != 0)
		{
			if (i == 0)
			{
				m_racerObjects[0].GetNode()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
			else
			{
				object.GetNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
	for (int i = 0; i < kNumBonusObjects; ++i)
	{
		const ArenaObject& object = m_bonusObjects[i];
		if (object.GetNode().Get() != 0)
		{
			object.GetNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			m_bonusTimers[i] = -1.0f;
		}
	}
	const ArenaObject& goal = m_goalObject[0];
	if (goal.GetNode().Get() != 0)
	{
		goal.GetNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void Race_GameTypeShinobi::CaptureRacer(int racerIndex, int captorIndex)
{
	if (m_targetRacer == racerIndex)
	{
		m_targetRacer = -1;
	}
	if (captorIndex >= 0)
	{
		AddCapturePoints(captorIndex);
	}
	m_capturedMask |= 1u << racerIndex;
	SetCentralString("PLAYER_CONVERTED");
	m_modeState = 2;
	{
		const SePtr<SeNodeBase > node = m_racerObjects[racerIndex].GetNode();
		SeNodeBase* const shown = node.Get();
		shown->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		const GenHashTable_AnimationHashes caught = HASH_React_FailedStunt;
		racer->RequestRacerReaction(caught, 0.0f, 1);
		RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(racer, 0x46, 0x226, 0x80, 2000);
		Racer* const first = RaceHandler::GetCar(0);
		if (first != 0)
		{
			const GenHashTable_AnimationHashes firstReaction = HASH_React_Finish1st;
			first->RequestRacerReaction(firstReaction, 0.0f, 1);
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(first, 0x47, 0x226, 0x80, 2000);
		}
		const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(kBurstOffset.f);
		GameEffectParticleSystem& burst = m_bursts[racerIndex];
		burst.Start(0.0f);
		burst.SetParticleSystemWorldTransform(offset, 0);
		m_burstTimers[racerIndex] = 2.0f;
		GameEffectParticleSystem& glow = m_glows[racerIndex];
		glow.Start(0.0f);
		glow.SetParticleSystemWorldTransform(offset, 0);
		const SlStringT<char> sound("Play_Player_Converted");
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
	}
	racer->m_services.GetService(ServiceHash_RACERNAVMARKER);
	racer->m_statusController.SetStatus(::status_SpinOut, 2.0f);
	const int active = RaceHandler::m_iNumActiveRacers;
	int free = 0;
	int lastFree = -1;
	for (int i = 0; i < active; ++i)
	{
		if ((m_capturedMask & (1 << i)) == 0)
		{
			++free;
			lastFree = i;
		}
	}
	if (active > 0 && free == 1)
	{
		m_lastCaptor = lastFree;
	}
	const int last = m_lastCaptor;
	if (last >= 0)
	{
		Racer* const lastRacer = (RaceHandler::m_ppCar != 0 && last < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[last] : 0;
		lastRacer->HandleScoringMessage(0x720E48B, 0, 1);
		float limit = 30.0f;
		if (active == 2)
		{
			limit = 60.0f;
		}
		else if (active == 3)
		{
			limit = 60.0f;
		}
		else if (active == 4)
		{
			limit = 45.0f;
		}
		if (m_time > limit)
		{
			m_time = limit;
		}
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if ((m_capturedMask & (1u << i)) == 0)
		{
			return;
		}
	}
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

void Race_GameTypeShinobi::OnPostIntegrate(float dt)
{
	const int active = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if ((m_capturedMask & (1 << i)) != 0 && racer != 0)
		{
			const ArenaObject& object = m_racerObjects[i];
			if (object.GetNode().Get() != 0)
			{
				SlSimdMath::SlVector4 position((SlSimdMath::SlVec(kAboveBomb.f) + SlSimdMath::SlVec(racer->GetPhysPosition())));
				{
					SlSimdMath::SlMatrix4A matrix;
					{
						const SePtr<SeNodeBase > node = object.GetNode();
						const SeInstanceTransformNode* const source = static_cast<const SeInstanceTransformNode*>(node.Get());
						SlSimdMath::SlVec(source->m_local.row[0]).Store(&matrix.r0.X());
						SlSimdMath::SlVec(source->m_local.row[1]).Store(&matrix.r1.X());
						SlSimdMath::SlVec(source->m_local.row[2]).Store(&matrix.r2.X());
					}
					SlSimdMath::SlVec(position).Store(&matrix.r3.X());
					SlMatrix4_PreRotateY(&matrix.AsMatrix4(), dt * 3.0f);
					{
						const SePtr<SeNodeBase > node = object.GetNode();
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
						SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
						target->SignalDirty();
					}
					{
						const SePtr<SeNodeBase > node = object.GetNode();
						SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_local, matrix.AsMatrix4());
						static_cast<SeInstanceTransformNode*>(node.Get())->m_bLocalChanged = 1;
						static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
						if (SeNodeBase::ms_SystemIsInEditMode != 0)
						{
							SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(node.Get())->m_local);
						}
					}
				}
			}
		}
	}
	const ArenaObject& goal = m_goalObject[0];
	if (goal.GetNode().Get() != 0)
	{
		goal.GetNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	const int targetIndex = m_targetRacer;
	Racer* const target = targetIndex != -1 ? RaceHandler::GetCar(targetIndex) : 0;
	if (target != 0 && goal.GetNode().Get() != 0)
	{
		SlSimdMath::SlVector4 position((SlSimdMath::SlVec(kAboveTarget.f) + SlSimdMath::SlVec(target->GetPhysPosition())));
		{
			SlSimdMath::SlMatrix4A matrix;
			{
				const SePtr<SeNodeBase > node = goal.GetNode();
				const SeInstanceTransformNode* const source = static_cast<const SeInstanceTransformNode*>(node.Get());
				SlSimdMath::SlVec(source->m_local.row[0]).Store(&matrix.r0.X());
				SlSimdMath::SlVec(source->m_local.row[1]).Store(&matrix.r1.X());
				SlSimdMath::SlVec(source->m_local.row[2]).Store(&matrix.r2.X());
			}
			SlSimdMath::SlVec(position).Store(&matrix.r3.X());
			SlMatrix4_PreRotateY(&matrix.AsMatrix4(), dt * 3.0f);
			{
				const SePtr<SeNodeBase > node = goal.GetNode();
				SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
				SlSimdMath::CopyMatrix(target->m_world, matrix.AsMatrix4());
				target->SignalDirty();
			}
			{
				const SePtr<SeNodeBase > node = goal.GetNode();
				SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_local, matrix.AsMatrix4());
				static_cast<SeInstanceTransformNode*>(node.Get())->m_bLocalChanged = 1;
				static_cast<SeInstanceTransformNode*>(node.Get())->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlSimdMath::CopyMatrix(static_cast<SeInstanceTransformNode*>(node.Get())->m_initialMatrix, static_cast<SeInstanceTransformNode*>(node.Get())->m_local);
				}
			}
		}
		goal.GetNode()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		unsigned int captors = 0;
		unsigned int others = 0;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				if ((m_capturedMask & (1 << i)) == 0 && m_targetRacer != i)
				{
					others |= (racer)->m_renderMask;
				}
				else
				{
					captors |= (racer)->m_renderMask;
				}
			}
		}
		const SePtr<SeNodeBase > node = goal.GetNode();
		static_cast<SeGraphNode*>(node.Get())->ModifyRenderMask(captors, others, 1);
	}
}

void Race_GameTypeShinobi::ModeUpdate(float dt)
{
	if (m_resetRequest != 0)
	{
		ActiveReset();
		m_resetRequest = 0;
	}
	if (Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
	m_roundTimer += dt;
	const int active = RaceHandler::m_iNumActiveRacers;
	if (oponentId != -1)
	{
		MarkPlayer(oponentId);
		oponentId = -1;
	}
	const float elapsed = m_startTime - m_time;
	if (static_cast<float>(g_Shinobi_EventTable[g_GameConfig.m_aiDifficulty > 2 ? 0 : g_GameConfig.m_aiDifficulty].m_scoreTimer) <= elapsed)
	{
		AddSurvivePoints();
		m_startTime = m_time;
	}
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		racer->m_statusController.ClearStatus(::status_GameModeFlag);
		float& burstTimer = m_burstTimers[i];
		if (0.0f < burstTimer)
		{
			burstTimer -= dt;
			if (burstTimer <= 0.0f)
			{
				m_bursts[i].Stop();
			}
		}
		if ((m_capturedMask & (1 << i)) == 0)
		{
			RacerNavMarker* const marker = static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
			if (marker != 0)
			{
				marker->Enable(0, 0, 0);
			}
		}
		else
		{
			racer->m_statusController.SetStatus(::status_GameModeFlag, kStatusForever);
			Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
			if (inventory != 0)
			{
				inventory->RemoveWeapon(0);
			}
			RacerNavMarker* const marker = racer != 0 ? static_cast<RacerNavMarker*>(racer->m_services.GetService(ServiceHash_RACERNAVMARKER)) : 0;
			if (marker != 0)
			{
				const int targetIndex = m_targetRacer;
				if (targetIndex == -1)
				{
					marker->Enable(0, 0, 0);
				}
				else
				{
					Racer* const target = (RaceHandler::m_ppCar != 0 && targetIndex >= 0 && targetIndex < RaceHandler::m_iNumCarsInRace) ? RaceHandler::m_ppCar[targetIndex] : 0;
					const SlSimdMath::SlVector4 position = target->GetPhysPosition();
					marker->SetTargetPosn(position, 0);
					marker->Enable(0, 0, 1);
					marker->m_icons[0] = VersusGetFaceHash(static_cast<unsigned int>(m_targetRacer));
				}
			}
		}
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		HUDUpdate(dt);
		m_pUI->UpdateDRC();
	}
	if (m_started == 0)
	{
		return;
	}
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_bumped != 0)
		{
			racer->m_bumped = 0;
			if (0.0f < m_roundTimer && (m_capturedMask & (1 << i)) != 0)
			{
				const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
				for (int j = 0; j < active; ++j)
				{
					if (i != 0 && i != j)
					{
						const SlSimdMath::SlVec offset = SlSimdMath::SlVec(RaceHandler::GetCar(j)->GetPhysPosition()) - position;
						if (SlSimdMath::Sqrt(SlSimdMath::Dot3(offset, offset)).X() < 5.0f)
						{
							if (i < kMaxRacers)
							{
								unsigned char& count = m_captureCounts[i];
								++count;
								SMS::MsgParam captures(count);
								racer->HandleScoringMessage(HASH_Score_ShinobiConverted3, &captures, 1);
							}
							CaptureRacer(j, i);
						}
					}
				}
				for (int k = 0; k < 12; ++k)
				{
					if (m_bonusTimers[k] < 0.0f)
					{
						const SlSimdMath::SlVector4& spot = racer->GetPhysPosition();
						const ArenaObject& object = m_bonusObjects[k];
						object.GetNode()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
						{
							const SePtr<SeNodeBase > node = object.GetNode();
						}
						PlaceBonus(object, 0.5f, spot);
						m_bonusTimers[k] = 0.0f;
						break;
					}
				}
			}
		}
	}
	for (int i = 0; i < active; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			WarningIndicatorService* const warning = static_cast<WarningIndicatorService*>(racer->m_services.GetService(ServiceHash_WARNINGINDICATOR));
			const bool free = (m_capturedMask & (1 << i)) == 0;
			racer->GetPhysPosition();
			unsigned int other = 1;
			for (int j = 0; j < active; ++j)
			{
				Racer* const holder = RaceHandler::GetCar(j);
				if (holder != 0)
				{
					if (!free || i == j || (m_capturedMask & other) == 0)
					{
						warning->SetShinobiWarning(j, 0, g_SlVector4_Zero);
					}
					else
					{
						const SlSimdMath::SlVector4 position = holder->GetPhysPosition();
						warning->SetShinobiWarning(j, 1, position);
					}
				}
				other = (other << 1) | (other >> 31);
			}
		}
	}
	if (m_clockOn == 0 && m_time < 30.0f)
	{
		for (int i = 0; i < active; ++i)
		{
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_view != Racer::kNoView)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
			}
		}
		m_clockOn = 1;
	}
	for (int k = 0; k < 12; ++k)
	{
		float& timer = m_bonusTimers[k];
		if (!(timer < 0.0f))
		{
			timer += dt;
			const ArenaObject& object = m_bonusObjects[k];
			if (!(timer > 0.5f))
			{
				const float scale = (timer + timer) * 7.0f;
				SlSimdMath::SlVector4 position;
				{
					const SePtr<SeNodeBase > node = object.GetNode();
					position = SlSimdMath::SlVec(&static_cast<const SeInstanceTransformNode*>(node.Get())->m_local.row[3].X());
				}
				PlaceBonus(object, scale, position);
			}
			else
			{
				timer = -1.0f;
				object.GetNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
}

void Race_GameTypeShinobi::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (!(!(m_roundTimer < 0.0f)))
	{
		return;
	}

	// which racers are these
	unsigned int firstIndex = 0xFFFFFFFF;
	unsigned int secondIndex = 0xFFFFFFFF;
	for (unsigned int i = 0; static_cast<int>(i) < kMaxRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (first == racer)
		{
			firstIndex = i;
		}
		else if (second == racer)
		{
			secondIndex = i;
		}
		if (firstIndex != 0xFFFFFFFF && secondIndex != 0xFFFFFFFF)
		{
			break;
		}
	}
	if (firstIndex == 0xFFFFFFFF || secondIndex == 0xFFFFFFFF)
	{
		return;
	}

	// a captor touching a free racer captures it
	const unsigned int captured = m_capturedMask;
	const unsigned int firstCaptured = (1u << firstIndex) & captured;
	const unsigned int secondCaptured = captured & (1u << secondIndex);
	if (firstCaptured != 0 && secondCaptured == 0)
	{
		if (firstIndex <= 4)
		{
			// the captor is told its capture count and whether it caught its target
			++m_captureCounts[firstIndex];
			const SMS::MsgParam params[2] = { SMS::MsgParam(static_cast<int>(m_captureCounts[firstIndex])),
											   SMS::MsgParam(static_cast<int>(m_targetRacer == static_cast<int>(secondIndex))) };
			first->HandleScoringMessage(HASH_Score_ShinobiConverted3, params, 2);
		}
		CaptureRacer(static_cast<int>(secondIndex), static_cast<int>(firstIndex));
		return;
	}
	if (firstCaptured == 0 && secondCaptured != 0)
	{
		if (secondIndex <= 4)
		{
			// the captor is told its capture count and whether it caught its target
			++m_captureCounts[secondIndex];
			const SMS::MsgParam params[2] = { SMS::MsgParam(static_cast<int>(m_captureCounts[secondIndex])),
											   SMS::MsgParam(static_cast<int>(m_targetRacer == static_cast<int>(firstIndex))) };
			second->HandleScoringMessage(HASH_Score_ShinobiConverted3, params, 2);
		}
		CaptureRacer(static_cast<int>(firstIndex), static_cast<int>(secondIndex));
	}
}

void Race_GameTypeShinobi::RaceEventInterface(int racerIndex, int event, int, void*)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		if (racer->IsLocallyControlled() && event == kRaceEvent_Start)
		{
			StartGame();
		}
	}
}

void Race_GameTypeShinobi::OnNetMessage_Respot(Racer* racer)
{
	if (racer != 0)
	{
		CaptureRacer(racer->m_index, -1);
	}
}

void Race_GameTypeShinobi::CreateEntities()
{
	SeDefinitionNode* definition =
		SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/shinobidisk_entity.mb:se_entity_shinobidisk.model").Get();
	if (definition != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			for (int i = 0; i < 5; ++i)
			{
				const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
				if (entity.Get() != 0)
				{
					if (m_racerObjects[i].GetNode().Get() != 0)
					{
						m_racerObjects[i].Destroy();
					}
					SlSimdMath::SlVector4 position;
					SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
					m_racerObjects[i].Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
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
			for (int i = 0; i < 12; ++i)
			{
				const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
				if (entity.Get() != 0)
				{
					if (m_bonusObjects[i].GetNode().Get() != 0)
					{
						m_bonusObjects[i].Destroy();
					}
					SlSimdMath::SlVector4 position;
					SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
					m_bonusObjects[i].Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
				}
			}
		}
	}
	definition = SeEntityManager::ms_pSE_RTTI_SINGLETON
		->FindDefinition("assets/default/gamemodes/scenes/generictargetarrow_entity.mb:se_entity_root_generictargetarrow.model")
		.Get();
	if (definition != 0)
	{
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root != 0)
		{
			const SePtr<SeInstanceEntityNode > entity(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
			if (entity.Get() != 0)
			{
				if (m_goalObject[0].GetNode().Get() != 0)
				{
					m_goalObject[0].Destroy();
				}
				SlSimdMath::SlVector4 position;
				SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(position);
				m_goalObject[0].Create(this, entity, position, 0, ArenaObject::kType_Collect, 0);
			}
		}
	}
}

int Race_GameTypeShinobi::GetJumboMapMode()
{
	return 0;
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeShinobi::Init()
{
	Reset();
}

// 0x008A9F60 folded on PC with Race_GameTypeJetSetTag::LoadedInit
void Race_GameTypeShinobi::LoadedInit()
{
	SetupLoadInit();
}

// 0x007A3F40 folded into Race_GameTypeBattle::GetInterestedInVehicularCollision on PC (identical code)
int Race_GameTypeShinobi::GetInterestedInVehicularCollision()
{
	return m_interestedInVehicularCollision != 0 && m_ghostHitTimer <= 0.0f;
}

int Race_GameTypeShinobi::EnableGameNodes(unsigned int enable)
{
	if (Race_GameTypeBase::EnableGameNodes(enable) == 0)
	{
		return 0;
	}
	if (enable != 0)
	{
		CreateEntities();
	}
	return 1;
}
