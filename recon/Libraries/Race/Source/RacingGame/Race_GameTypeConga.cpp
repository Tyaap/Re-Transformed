#include "SlCore/Common/FnvHashLiteral.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "RaceHandler.h"
#include "Race_GameTypeConga.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeTArray.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SmsMsgParam.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Race_GameTypeBase.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameConfig.h"
#include "GameEffectParticleSystem.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Track.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/WeaponObjectCollision.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "RacerNavMarker.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeEntityManager.h"
#include "CameraManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeCamera.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "eRaceModeEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <new>
#include <string.h>
#include <math.h>
#include "SeCore/Common/SeTickRate.h"

// The "conga" (collect a chain of followers) arena mode: racers pick up bots that follow them in a chain and bank them
// at a goal; touching another racer or being hit drops the chain. Per racer: the chain length, the chain's bot ids (32
// per racer), the longest chain. Mode events: 1 completed, 4 bot picked up, 8 drop the chain, 0x10 bot stolen from
// another chain, 0x400 create bots. The g_Conga_* names follow the worksheet columns; the particle effect member names
// follow the particle systems the objects instance. Guessed: the other member names. StartSetupLoad queues the mode's
// tuning file ("GameData\CrazyConga_Tuning.dat") for reloading when it exists. The mode's objects. Every CongaObject
// keeps its node (the node's world position and its transform position). A bot (0x720 bytes, 32 of them) has its
// collision phantom (active while its flag is set), its spin, collected state, its particle effect, its own position,
// timers (the host side timer and the bob timer) and its owner. A goal (0x450 bytes, 4 of them) has two particle
// systems (the ring and the marker) and its own. Mode members: the bot and goal counts, the active goal, the bot check
// timer, the zone switch timer, goals still to create, per racer the pick-ups and the chain (length, ids, per link, and
// totals). Chains. ReParent: a racer steals a bot (and every bot after it) from the bot's owner: the message, both
// reactions (React_Finish1st the thief, React_FinishLast the victim), the bot's steal effect, the thief's steal count,
// and the links move over (each bot's owner and host timer set). Drop: a racer loses the bot (0xFF: its last) and
// everything after it (briefly immune, status 0x1000000 for 0.5 s; the drop effect on each bot). Touchdown: a bot of a
// local player's chain reaches the zone: the link counts (per link and total) are kept, the zone timer is reset, the
// banked count grows and the score message shows the dancers, the multiplier (the score multiplier to the power of
// dancers / the multiplier step) and the total; the bot's bank effect plays. UpdateMiniMapIcons adds the visible goals.
// The collision listener passes the racer that touched the object, or for a bot touching a goal (or a goal touching a
// bot) banks the bot when that goal is the active one. Placing the objects. Init (goal and bot) takes the node, puts it
// at the position (world and local matrices, marking the node's cache bit and the moved flag), keeps the object's
// index, sets up its collision phantom (owner and node) and adds it to the collision world. The goal is active; the bot
// starts free (no owner), keeps its own position and a random bob phase. EnableGameNodes finds the bot spawns
// ("Conga_spawn1" .. "32") and goal spawns ("Conga_goal_spawn1" .. "4") by tag, then destroys every bot.
// UpdateNavigationMarkers points each local player's marker at the racer with the longest chain (more than 2), else at
// the active goal (3 above it). Construction of the mode's objects. The CongaObject part clears the node, sets up the
// collision listener (its owner cleared) and the phantom, whose box is made, named ("Conga bot Collision" / "Conga goal
// Collision"), given its filter, shape and listener, its collision group and mask (unless already registered), and two
// more calls on the shape. A bot has six particle systems; a goal three, and registers its phantom for network
// collisions. The destructors undo it in reverse. CreateGoal / CreateBot: the object is destroyed when it still has a
// node, its model instanced under the scene root (the morolian ship / the morolian, found by the hash of its path) and
// set down where a ray from its spawn point straight down (0, -2.5, 0) meets the world (the mode's ray and its first
// hit; a goal floats 3 m above it), then its particle systems are made again: the goal's (target zone, spawn, despawn)
// under the track root and stopped, more than one goal starting hidden; the bot's (hover glow and spawn running,
// pick-up, teleport, stolen and dropped stopped) under its node. The per-frame placement of the dancers. One bot a
// frame probes the ground below it (a ray 20 m down from 1 m above). Each racer's chain follows it: every dancer keeps
// a spacing behind the one in front (1.85 m behind the racer, 0.75 m between dancers; stretched up to 10 % when it
// falls behind), is pushed out of the dancers ahead of it, faces the nearest racer within 10 m (or the way the chain
// goes), blends in from where it was collected and bobs, the wave growing along the chain. The farthest dancer that is
// closer to the camera than the racer is kept per racer. A chain timer running out drops the chain. Free dancers settle
// onto the ground, bob in place and turn to a racer within 5 m.

class SlBody;

namespace
{
	// the mode's race mode events. Guessed: the names.
	enum
	{
		kModeEvent_MoveGoal = 2,
		kModeEvent_PickUp = 4,
		kModeEvent_Drop = 8,
		kModeEvent_Steal = 0x10,
		kModeEvent_CreateBots = 0x400
	};

	const unsigned int kNumChains = 10;
	const unsigned int kChainSize = 32;

	const unsigned int kNumBots = 32;
	const unsigned int kNumGoals = 4;
	const float kCollectedHostTime = 0.33f;
	const float kRingDrop = 3.0f;

	const unsigned int kBotDrop_Last = 0xFF;
	const float kChainMessageTime = 4.0f;
	const float kDropImmunity = 0.5f;

	const unsigned int kNumGoalSpawns = 4;
	const float kChainMarkerMinimum = 2.0f;
	const float kGoalMarkerHeight = 3.0f;

	const float kProbeLift = 1.0f;
	const float kProbeMiss = 19.0f;
	const float kNoGround = -999.0f;
	const float kSettleRate = 5.0f;
	const float kFacingRange = 10.0f;
	const double kFreeFacingRange = 25.0;
	const float kNoRacer = 9999.0f;
	const float kLeadGap = 1.85f;
	const float kLeadSlack = 1.7f;
	const float kDancerGap = 0.75f;
	const float kDancerSlack = 0.65f;
	const float kMaxStretch = 1.1f;
	const float kDancerOverlap = 1.9f;
	const float kFollowShare = 0.4f;  // of the way to its place at each of the original's updates (SeTickRate)
	const float kStretchRate = 96.5663f;  // a second (the original kept a fifth of the stretch an update)
	const float kDanceLift = 0.33f;
	const float kWaveStart = 0.1f;
	const float kWaveStep = 0.1f;
	const double kWaveSize = static_cast<double>(0.6f) * 0.1f;
	const float kBobSize = 0.6f;

	__declspec(align(16)) const float kProbeDown[4] = { 0.0f, -20.0f, 0.0f, 0.0f };

	// the model instanced under the scene root (null when it or the root is missing); the instance is constructed once.
	// Guessed: the name.
	SePtr<SeInstanceEntityNode> InstanceModel(unsigned int hash)
	{
		// neither the definition nor the root is held while the model is instanced
		SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(hash).Get();
		if (definition == 0)
		{
			return SePtr<SeInstanceEntityNode>();
		}
		SeInstanceNode* const root = static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		if (root == 0)
		{
			return SePtr<SeInstanceEntityNode>();
		}
		return SePtr<SeInstanceEntityNode>(static_cast<SeInstanceEntityNode*>(definition->Instance(0, root, 1).Get()));
	}
}

extern const char* g_Conga_TuningFile = "GameData\\CrazyConga_Tuning.dat";  // 0x00B89904  "GameData\\CrazyConga_Tuning.dat"
int Race_GameTypeConga::m_TimeLimit = 300;  // 0x00B899C4  "Time_limit"
int Race_GameTypeConga::m_ScoreLimit = 1000;  // 0x00B89A40  "Score_target"
int Race_GameTypeConga::m_TargetZoneSwitchTime = 30;  // 0x00B89A44
int Race_GameTypeConga::m_MaxChainLength = 32;  // 0x00B89A48
int Race_GameTypeConga::m_ScorePerDancer = 100;  // 0x00B89A4C
int Race_GameTypeConga::m_MultiplierThresh = 5;  // 0x00B89A50
int Race_GameTypeConga::m_ScoreMultiplier = 2;  // 0x00B89A54

void Race_GameTypeConga::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int columnIndex)
{
	if (data != 0)
	{
		Worksheet* const sheet = data->GetWorksheet(sheetName);
		if (sheet != 0)
		{
			Column* const column = sheet->GetColumnByIndex(columnIndex);
			if (column != 0)
			{
				m_TimeLimit = column->GetInt("Time_limit", 0);
				m_ScoreLimit = column->GetInt("Score_target", 0);
				m_TargetZoneSwitchTime = column->GetInt("Target_zone_switch_timer", 0);
				m_ScorePerDancer = column->GetInt("Score_per_dancer", 0);
				m_MultiplierThresh = column->GetInt("Dancers_multiplier", 0);
				m_ScoreMultiplier = column->GetInt("Score_multiplier", 0);
				m_MaxChainLength = column->GetInt("Max_chain_length", 0);
			}
		}
	}
	Reset();
}

void Race_GameTypeConga::UpdateGameOverCheck()
{
	// the mode ends when the clock runs out or the leader passes the target score
	int leader = -1;
	int bestScore = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0 && stats->m_score > bestScore)
			{
				leader = i;
				bestScore = stats->m_score;
			}
		}
	}
	if (m_time <= 0.0f || bestScore > m_ScoreLimit)
	{
		SendNetMessage_RaceModeEvent(leader, eRaceModeEvent_GameWon, 0, 0);
	}
}

void Race_GameTypeConga::RaceEventInterface(int racerIndex, int event, int, void*)
{
	// a locally controlled racer that is hit drops its whole chain
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		if (racer->IsLocallyControlled() && event == kRaceEvent_WeaponHit &&
			(racer->m_statusController.m_activeStatusMask & status_Immune) == 0)
		{
			SendNetMessage_RaceModeEvent(racer->m_index, kModeEvent_Drop, kBotDrop_Last, 0);
		}
	}
}

void Race_GameTypeConga::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	m_ghostHitTimer = 2.0f;
	if (second == 0 || first == 0)
	{
		return;
	}

	// both racers drop their chains, from the first bot on
	const int* const lengths = m_chainLength;
	const int* const chains = &m_chainBots[0][0];
	int id = first->m_index;
	if (lengths[id] > 0)
	{
		SendNetMessage_RaceModeEvent(id, kModeEvent_Drop, chains[id * 32], 0);
	}
	id = second->m_index;
	if (lengths[id] > 0)
	{
		SendNetMessage_RaceModeEvent(id, kModeEvent_Drop, chains[id * 32], 0);
	}
}

void Race_GameTypeConga::UnparentBots(int mask)
{
	int bot = 0;
	if (m_chainCount <= 0)
	{
		return;
	}
	while ((mask & (1 << (bot & 0x1F))) == 0)
	{
		if (m_chainCount <= ++bot)
		{
			return;
		}
	}
	const int owner = m_bots[bot].m_owner;
	if (owner == -1 || m_chainLength[owner] <= 0)
	{
		return;
	}
	for (int i = 0; i < 32; ++i)
	{
		m_chainLinks[owner][i] = 0;
		m_chainBots[owner][i] = -1;
	}
	m_pendingDancers[owner] = 0;
	m_chainTimers[owner] = 0.0f;
	m_chainLength[owner] = 0;
}

void Race_GameTypeConga::DestroyCongaBots(int mask, int)
{
	for (unsigned int i = 0; i < kNumBots; ++i)
	{
		if ((mask & (1 << i)) != 0)
		{
			m_bots[i].Destroy();
		}
	}
}

void Race_GameTypeConga::Collect(int racer, int bot)
{
	// not in the original: the test
	if (RaceHandler::GetCar(racer) == 0 || static_cast<unsigned int>(bot) >= kNumBots || m_chainLength[racer] >= static_cast<int>(kNumBots))
	{
		return;
	}
	m_chainBots[racer][m_chainLength[racer]] = bot;
	m_bots[bot].m_collected = 1;
	m_bots[bot].m_owner = racer;
	m_bots[bot].m_hostTimer = kCollectedHostTime;
	m_bots[bot].m_timer = 1.0f;
	++m_chainLength[racer];
	++m_pickUps[racer];
	m_bots[bot].m_pickUpEffect.Start(0.0f);
	m_bots[bot].m_pickUpEffect.Restart();
}

void Race_GameTypeConga::ReParent(int racer, int bot)
{
	if (static_cast<unsigned int>(bot) >= kNumBots)  // not in the original: the test
	{
		return;
	}
	const int owner = m_bots[bot].m_owner;
	if (RaceHandler::GetCar(racer) == 0 || RaceHandler::GetCar(owner) == 0)  // not in the original: the test
	{
		return;
	}
	char thief[64];
	char victim[64];
	char text[256];
	Race_GameTypeBase::GetPlayerName(racer, thief);
	Race_GameTypeBase::GetPlayerName(owner, victim);
	sprintf_s(text, sizeof(text), "%s has stolen conga cacti from %s!", thief, victim);
	Race_GameTypeBase::ShowMessageText(text, kChainMessageTime, -1, 0, 0, 1);
	if (racer == owner)
	{
		return;
	}
	RaceHandler::GetCar(racer)->RequestRacerReaction(HASH_React_Finish1st, 0.0f, 1);
	RaceHandler::GetCar(owner)->RequestRacerReaction(HASH_React_FinishLast, 0.0f, 1);
	m_bots[bot].m_stolenEffect.Start(0.0f);
	m_bots[bot].m_stolenEffect.Restart();
	++m_steals[racer];
	for (unsigned int i = 0; i < 32; ++i)
	{
		if (m_chainBots[owner][i] == bot)
		{
			int length = m_chainLength[racer];
			m_chainLength[owner] = static_cast<int>(i);
			while (i < 32 && length < 32 && m_chainBots[owner][i] != -1)  // not in the original: the limits
			{
				m_chainBots[racer][length] = m_chainBots[owner][i];
				m_chainBots[owner][i] = -1;
				const int moved = m_chainBots[racer][length];
				CongaBot* const movedBot = &m_bots[moved];
				movedBot->m_hostTimer = kCollectedHostTime;
				movedBot->m_owner = racer;
				++length;
				++i;
			}
			m_chainLength[racer] = length;
			return;
		}
	}
}

void Race_GameTypeConga::Drop(int racer, int bot)
{
	if (RaceHandler::GetCar(racer) == 0)  // not in the original: the test
	{
		return;
	}
	if (bot == static_cast<int>(kBotDrop_Last) && 0 < m_chainLength[racer])
	{
		bot = m_chainBots[racer][(m_chainLength[racer] - 1)];
	}
	Racer* const car = RaceHandler::GetCar(racer);
	if (car != 0)
	{
		car->m_statusController.SetStatus(status_Immune, kDropImmunity);
	}
	char name[64];
	char text[256];
	Race_GameTypeBase::GetPlayerName(racer, name);
	sprintf_s(text, sizeof(text), "%s has lost some conga cacti!", name);
	Race_GameTypeBase::ShowMessageText(text, kChainMessageTime, -1, 0, 0, 1);
	RaceHandler::GetCar(racer)->RequestRacerReaction(HASH_React_FinishLast, 0.0f, 1);
	for (unsigned int i = 0; i < 32; ++i)
	{
		if (m_chainBots[racer][i] != bot)
		{
			continue;
		}
		m_chainLength[racer] = static_cast<int>(i);
		while (i < 32 && m_chainBots[racer][i] != -1)  // not in the original: the limit
		{
			m_bots[m_chainBots[racer][i]].m_droppedEffect.Start(0.0f);
			m_bots[m_chainBots[racer][i]].m_droppedEffect.Restart();
			m_bots[m_chainBots[racer][i]].m_collected = 0;
			CongaBot* const droppedBot = &m_bots[m_chainBots[racer][i]];
			droppedBot->m_hostTimer = kCollectedHostTime;
			droppedBot->m_owner = -1;
			m_chainBots[racer][i] = -1;
			++i;
		}
	}
}

void Race_GameTypeConga::ResetCounters(int racerIndex, unsigned int release)
{
	unsigned int mask = 0;
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0 && m_pendingDancers[racerIndex] != 0)
	{
		const SMS::MsgParam pending(m_pendingDancers[racerIndex]);
		racer->HandleScoringMessage(HASH_Score_CrazycongaAwesomereturn, &pending, 1);
		m_totalScores[racerIndex] += m_pendingDancers[racerIndex];
	}
	for (unsigned int i = 0; i < kChainSize; ++i)
	{
		m_chainLinks[racerIndex][i] = 0;
	}
	m_chainTimers[racerIndex] = 0.0f;
	m_pendingDancers[racerIndex] = 0;
	if (release == 0)
	{
		return;
	}
	for (int i = 0; i < m_chainCount; ++i)
	{
		int& bot = m_chainBots[racerIndex][i];
		const int index = bot;
		bot = -1;
		if (index >= 0)  // not in the original: the test (an empty place shifted by -1)
		{
			mask |= 1u << index;
		}
	}
	int steps = m_pendingDancers[racerIndex] / m_MultiplierThresh;
	int multiplier = 1;
	for (; 0 < steps; --steps)
	{
		multiplier = multiplier * m_ScoreMultiplier;
	}
	RaceHandler::GetCar(racerIndex)->SendNetMessage_Score(0, m_chainLength[racerIndex] * m_ScorePerDancer * multiplier);
	if (m_longestChain[racerIndex] < m_chainLength[racerIndex])
	{
		m_longestChain[racerIndex] = m_chainLength[racerIndex];
	}
	m_chainLength[racerIndex] = 0;
	if (mask != 0)
	{
		Race_GameTypeBase::SendNetMessage_RaceModeEvent(0, kModeEvent_CreateBots, static_cast<int>(mask), 0);
	}
}

void Race_GameTypeConga::Completed()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	int best = 0;
	int mostSteals = 0;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0)
			{
				stats->m_finished = 1;
			}
		}
		if (m_longestChain[i] > best)
		{
			best = m_longestChain[i];
		}
		if (m_steals[i] > mostSteals)
		{
			mostSteals = m_steals[i];
		}
	}

	if (best != 0)
	{
		// the longest chain of the event gets an award
		for (int i = 0; i < numRacers; ++i)
		{
			if (m_longestChain[i] == best)
			{
				RaceHandler::GetCar(i)->HandleScoringMessage(HASH_Score_EndingCrazycongaBestcombo, 0, 1);
			}
		}
	}
	m_finished = 1;
}

// the timer (shown once under 30 seconds left), the intro once, and the chao ids: this racer, the racer to
// compare against, and the leader
void Race_GameTypeConga::UpdateHud(float)
{
	const float left = m_time;
	const float limit = static_cast<float>(m_TimeLimit);
	bool showTimer = false;
	if (left < 30.0f && m_showTimer != 0)
	{
		showTimer = true;
		m_showTimer = 0;
	}
	const int leader = RaceHandler::m_pRacePositions[0].m_racer;
	const int second = RaceHandler::m_pRacePositions[1].m_racer;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		HUD::HUDManager* const hud = RaceHandler::m_pWorld->m_pHUDManager;
		if (m_showIntro != 0)
		{
			hud->HandleMessage(HUD::HUD_MSG_CHAO_SHOW, racer->m_view, 0, 0);
		}
		if (showTimer)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
		}
		if (left < 30.0f)
		{
			// time left, time limit, unused, style
			const HUD::MsgParam timer[4] = { HUD::MsgParam(left), HUD::MsgParam(limit), HUD::MsgParam(0),
											   HUD::MsgParam(HUD::TimerFormat_Floor) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, racer->m_view, timer, 4);
		}
		// this racer, the racer to compare against, the leader
		const int self = racer->m_index;
		const HUD::MsgParam params[3] = { HUD::MsgParam(self), HUD::MsgParam(self == leader ? second : leader),
											HUD::MsgParam(leader) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CHAO_SET_IDS_2, racer->m_view, params, 3);
	}
	m_showIntro = 0;
}

void CongaBot::ResolveCollision(Racer* racer, unsigned int isWeapon)
{
	if (racer == 0 || (Network_IsNetworkGame() && !Network_AmIHost()))
	{
		return;
	}

	const int racerId = racer->m_index;
	if (isWeapon == 0)
	{
		if (m_collected == 0)
		{
			// a free bot joins the racer's chain
			m_pMode->SendNetMessage_RaceModeEvent(racerId, kModeEvent_PickUp, m_index, 0);
			return;
		}
		if (m_collected == 1 && racerId != m_owner && m_hostTimer <= 0.0f)
		{
			// stolen from somebody else's chain
			const GenHashTable_AnimationHashes celebrate = HASH_React_Finish1st;
			RaceHandler::GetCar(racerId)->RequestRacerReaction(celebrate, 0.0f, 1);
			m_pMode->SendNetMessage_RaceModeEvent(racerId, kModeEvent_Steal, m_index, 0);
			racer->HandleScoringMessage(HASH_Score_CrazycongaSteal, 0, 1);
		}
	}
	else if (m_collected == 1)
	{
		// a weapon hit on a chained bot breaks its owner's chain
		const int ownerId = m_owner;
		if (racerId != ownerId)
		{
			Racer* const owner = RaceHandler::GetCar(ownerId);
			if (owner != 0 && (owner->m_statusController.m_activeStatusMask & status_Immune) == 0)
			{
				m_pMode->SendNetMessage_RaceModeEvent(ownerId, kModeEvent_Drop, kBotDrop_Last, 0);
				owner->HandleScoringMessage(HASH_Score_CrazycongaBreak, 0, 1);
			}
		}
	}
}

void CongaGoal::ResolveCollision(Racer* racer, unsigned int)
{
	if (racer != 0 && Network_IsNetworkGame())
	{
		Network_AmIHost();
	}
}

void Race_GameTypeConga::Reset()
{
	m_botCheckTimer = 0.0f;
	m_goalSwitchTimer = 0.0f;
	m_chainCount = 0;
	m_resetFlag = 1;
	m_leader = -1;
	m_groundProbe = 0;
	m_showIntro = 1;
	m_showTimer = 1;
	m_interestedInVehicularCollision = 1;
	for (unsigned int i = 0; i < kNumChains; ++i)
	{
		m_chainLength[i] = 0;
		for (unsigned int j = 0; j < kChainSize; ++j)
		{
			m_chainBots[i][j] = -1;
		}
		m_longestChain[i] = 0;
		m_steals[i] = 0;
		m_pickUps[i] = 0;
		m_totalScores[i] = 0;
		ResetCounters(static_cast<int>(i), 0);
	}
	for (unsigned int i = 0; i < kNumBots; ++i)
	{
		m_botGround[i] = kNoGround;
	}
	InitialiseTimer(static_cast<float>(m_TimeLimit), 0.0f, 1, 1, 30.0f);
	Race_GameTypeBase::Reset();
}

void Race_GameTypeConga::Touchdown(int bot)
{
	const int owner = m_bots[bot].m_owner;
	if (owner < 0)
	{
		return;
	}
	Racer* const car = RaceHandler::GetCar(owner);
	if (car == 0)
	{
		return;
	}
	const int control = car->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}
	for (int i = 0; i < m_chainCount; ++i)
	{
		if (m_chainBots[owner][i] != bot || m_chainLinks[owner][i] != 0)
		{
			continue;
		}
		m_chainLinks[owner][i] = 1;
		m_chainTimers[owner] = 1.0f;
		const int dancers = ++m_pendingDancers[owner];
		int multiplier = 1;
		for (int steps = dancers / m_MultiplierThresh; 0 < steps; --steps)
		{
			multiplier *= m_ScoreMultiplier;
		}
		char text[256];
		sprintf_s(text, sizeof(text), "DANCERS: %d x MULT: %d x %d = %d", dancers, multiplier, m_ScorePerDancer,
			dancers * m_ScorePerDancer * multiplier);
		Race_GameTypeBase::ShowMessageText(text, kChainMessageTime, -1, 0, 0, 1);
		m_bots[bot].m_teleportEffect.Start(0.0f);
		m_bots[bot].m_teleportEffect.Restart();
	}
}

void CongaBot::Update(float dt)
{
	if ((!Network_IsNetworkGame() || Network_AmIHost()) && m_hostTimer > 0.0f)
	{
		m_hostTimer -= dt;
	}
	SeInstanceEntityNode* const node = m_pNode.Get();
	if (node == 0)
	{
		return;
	}
	if (m_phantom.m_pWorld != 0)
	{
		SlSimdMath::SlMatrix4 matrix;
		SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
		SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
		matrix.row[3] = node->m_world.row[3];
		SlMatrix4_PreRotateY(&matrix, m_spin);
		SlCollisionPhantom* const phantom = &m_phantom;
		phantom->SetWorldTransform(matrix);
		phantom->InternalCheckPairs(1);
	}
	if (m_timer > 0.0f)
	{
		m_timer -= dt;
	}
	const float bob = m_bobTimer + dt;
	m_bobTimer = bob;
	if (bob > 1.0f)
	{
		m_bobTimer = bob - 1.0f;
	}
}

void CongaCollisionListener::OnAddResult(const SlCollisionResultInfo& info)
{
	const unsigned int flagsA = info.m_pShapeA->m_collisionType;
	const unsigned int flagsB = info.m_pShapeB->m_collisionType;
	Racer* racer = 0;
	unsigned int weapon = 0;
	if ((flagsA & CollisionTypes_Weapon) != 0 || static_cast<signed char>(flagsB) < 0)
	{
		// a weapon: the racer that fired it
		const SlCollisionListener* const listener = ((flagsA & CollisionTypes_Weapon) != 0 ? info.m_pObjectA : info.m_pObjectB)->m_pListener;
		if (listener != 0)
		{
			const WeaponObjectCollision* const user = static_cast<const WeaponObjectCollision*>(listener);
			racer = user->m_pWeapon->m_pLastOwner;
			if (racer == 0)
			{
				racer = user->m_pWeapon->m_pOwnerRacer;
			}
			weapon = 1;
		}
	}
	else if ((flagsA & CollisionTypes_Racer) != 0 || (flagsB & CollisionTypes_Racer) != 0)
	{
		// a vehicle body
		const SlCollisionObject* const object = (flagsA & CollisionTypes_Racer) != 0 ? info.m_pObjectA : info.m_pObjectB;
		const SlBody* const body = object->GetAsPhysicsBody();
		if (body != 0)
		{
			m_pOwner->ResolveCollision(RaceHandler::GetCarWithPhysicsBody(body), 0);
			return;
		}
	}
	else if ((flagsA & CollisionTypes_Arena) != 0 && info.m_pObjectA->m_pListener != 0)
	{
		// another conga object: a bot reaching the active goal
		const SlCollisionListener* const listener = info.m_pObjectA->m_pListener;
		const CongaObject* const other = static_cast<const CongaCollisionListener*>(listener)->m_pOwner;
		if (m_pOwner->m_active != 0)
		{
			if (other->m_active == 0)
			{
				if (m_pOwner->m_index == m_pOwner->m_pMode->m_leader)
				{
					m_pOwner->m_pMode->Touchdown(other->m_index);
					m_pOwner->ResolveCollision(0, 0);
					return;
				}
			}
		}
		else if (other->m_active != 0 && other->m_index == m_pOwner->m_pMode->m_leader)
		{
			m_pOwner->m_pMode->Touchdown(m_pOwner->m_index);
			m_pOwner->ResolveCollision(0, 0);
			return;
		}
	}
	m_pOwner->ResolveCollision(racer, weapon);
}

void Race_GameTypeConga::StartSetupLoad()
{
	if (ResourceManager::FileExists(SlStringT<char>(g_Conga_TuningFile)))
	{
		Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(g_Conga_TuningFile));
	}
}

void Race_GameTypeConga::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(g_Conga_TuningFile));
	if (data == 0)
	{
		return;
	}
	excel.Load(data);
	PopulateSetup(&excel, "CrazyConga_Events", GameManager::m_GameConfig.m_difficulty);
}

// the node (when there is one) leaves the phantom, is told to go with 1
// and is released; the phantom leaves the collision world.
void CongaObject::Destroy()
{
	SeInstanceEntityNode* const node = m_pNode.Get();
	if (node != 0)
	{
		m_listener.m_pNode = 0;
		node->RemoveFromGraph(1);
		m_pNode = 0;
	}
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_phantom);
}

// the track's root node
SePtr<SeNodeBase> Track::GetRootNode() const
{
	return SePtr<SeNodeBase>(m_pNode);
}

SePtr<SeNodeBase> CongaObject::GetNode() const
{
	return SePtr<SeNodeBase>(m_pNode);
}

int Race_GameTypeConga::EnableGameNodes(unsigned int enable)
{
	Race_GameTypeArenaBase::EnableGameNodes(enable);
	if (enable != 0)
	{
		Se_TPointerArray<SeManagedNode> found;
		m_chainCount = 0;
		m_goalCount = 0;
		const SeManagerBase* const tagged = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
		if (tagged != 0)
		{
			char tag[256];
			for (unsigned int i = 0; i < kNumBots; ++i)
			{
				sprintf_s(tag, sizeof(tag), "Conga_spawn%i", i + 1);
				if (tagged->FindInstancesByTag(tag, found) != 0)
				{
					const SePtr<SeNodeBase> spawn(found[0]);
					m_botSpawns[m_chainCount++] = spawn;
				}
			}
			for (unsigned int i = 0; i < kNumGoalSpawns; ++i)
			{
				sprintf_s(tag, sizeof(tag), "Conga_goal_spawn%i", i + 1);
				if (tagged->FindInstancesByTag(tag, found) != 0)
				{
					const SePtr<SeNodeBase> spawn(found[0]);
					m_goalSpawns[m_goalCount++] = spawn;
				}
			}
		}
	}
	DestroyCongaBots(-1, 0);
	return 1;
}

void Race_GameTypeConga::PostUpdate(float dt)
{
	// not in the original: at every tick (GameManager::OnPostUpdate), the
	// chain's eases by the time (SeTickRate); the ground probe goes round the
	// bots one an update (sooner at a higher tick rate)
	if (++m_groundProbe >= static_cast<int>(kNumBots))
	{
		m_groundProbe = 0;
	}
	if (m_bots[m_groundProbe].GetNode().Get() != 0)
	{
		SlSimdMath::SlVector4 start = m_bots[m_groundProbe].GetPosn();
		start.Y() += kProbeLift;
		const SlSimdMath::SlVector4 down = SlSimdMath::ConstantAt(kProbeDown);
		if (m_ray.RayCast(start, down, CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200, 0, 0, 0.0f, 0xFFFFFFFF))
		{
			const SlSimdMath::SlVector4 hit = m_ray.m_pResults->m_point;
			m_botGround[m_groundProbe] = hit.Y();
		}
		else
		{
			const float ground = start.Y() - kProbeMiss;
			m_botGround[m_groundProbe] = ground;
		}
	}

	for (int r = 0; static_cast<unsigned int>(r) < kNumChains; ++r)
	{
		if (m_chainLength[r] <= 0)
		{
			m_chainCameraBlock[r] = 0.0f;
		}
		else
		{
			float block = 0.0f;
			const SlSimdMath::SlVector4 racerPos =
				static_cast<SeInstanceTransformNode*>(RaceHandler::GetCar(r)->GetNode().Get())->m_local.row[3];
			SlSimdMath::SlVector4 cameraPos = racerPos;
			SeWindowNode* const viewport = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(RaceHandler::GetCar(r)).Get();
			if (viewport != 0)
			{
				SeInstanceCameraNode* const camera = viewport->m_pCamera.Get();
				if (camera != 0)
				{
					cameraPos = SlSimdMath::SlVec(camera->m_world.row[3]);
				}
			}
			float bobTime = 0.0f;
			float wave = kWaveStart;
			const float racerCamera = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(racerPos) - cameraPos)).X();
			for (int j = 0; j < m_chainLength[r]; ++j)
			{
				const int& entry = m_chainBots[r][j];
				if (entry == -1)
				{
					break;
				}
				if (j == 0)
				{
					bobTime = m_bots[entry].m_bobTimer;
				}
				SlSimdMath::SlVector4 prev = racerPos;
				const SlSimdMath::SlVector4 botPos = m_bots[entry].GetPosn();
				SlSimdMath::SlVec diff = SlSimdMath::SlVec(botPos) - racerPos;
				float gap = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(diff)).X();
				if (m_bots[entry].m_timer <= 0.0f)
				{
					const float camera = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(botPos) - cameraPos)).X();
					if (block < gap && camera < racerCamera)
					{
						block = gap;
					}
				}
				if (j > 0)
				{
					prev = m_bots[m_chainBots[r][j - 1]].GetPosn();
					diff = SlSimdMath::SlVec(botPos) - prev;
					gap = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(diff)).X();
				}
				const Racer* nearest = 0;
				float nearestDistance = kNoRacer;
				SlSimdMath::SlVector4 toRacer;
				for (unsigned int k = 0; k < kNumChains; ++k)
				{
					if (k == static_cast<unsigned int>(r))
					{
						continue;
					}
					const Racer* const racer = RaceHandler::GetCar(k);
					if (racer == 0)
					{
						continue;
					}
					const SlSimdMath::SlVec offset = SlSimdMath::SlVec(racer->GetPhysPosition()) - botPos;
					const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
					if (distance < kFacingRange && distance < nearestDistance)
					{
						nearestDistance = distance;
						toRacer = offset;
						nearest = racer;
					}
				}
				float angle;
				if (nearest != 0)
				{
					angle = atan2f(toRacer.X(), toRacer.Z());
				}
				else
				{
					const SlSimdMath::SlVector4 way = diff;
					angle = atan2f(way.X(), way.Z()) - kPi;
				}
				m_bots[entry].m_spin = angle;
				float spacing;
				float slack;
				if (j == 0)
				{
					spacing = kLeadGap;
					slack = kLeadSlack;
				}
				else
				{
					spacing = kDancerGap;
					slack = kDancerSlack;
				}
				if (spacing < gap)
				{
					const double eased = spacing + (gap - spacing) * SeTickRate::Kept(kStretchRate, dt);
					const double most = spacing * kMaxStretch;
					gap = static_cast<float>(eased < most ? eased : most);
				}
				else
				{
					gap = slack;
				}
				SlSimdMath::SlVec target = SlSimdMath::Normalise3(diff) * SlSimdMath::SlVec(gap, gap, gap, 1.0f) + prev;
				for (int k = j - 1; k > -1; --k)
				{
					SlSimdMath::SlVector4 ahead;
					if (k == 0)
					{
						ahead = racerPos;
					}
					else
					{
						ahead = m_bots[m_chainBots[r][k - 1]].GetPosn();
					}
					SlSimdMath::SlVector4 away = target - SlSimdMath::SlVec(ahead);
					const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(away))).X();
					const float clearance = k == 0 ? kLeadGap : kDancerGap * kDancerOverlap;
					if (clearance > distance)
					{
						if (!(away.Y() > 0.0f))
						{
							away.Y() = 0.0f;
						}
						target = SlSimdMath::Normalise3(SlSimdMath::SlVec(away)) * SlSimdMath::SlVec(clearance, clearance, clearance, 1.0f) + ahead;
					}
				}
				float scale = 1.0f;
				// (the part of its place a joining bot kept an update in the original, the timer's, as a rate a second)
				const float blend = m_bots[entry].m_timer > 0.0f ? SeTickRate::Kept(SeTickRate::RateOfShare(1.0f - m_bots[entry].m_timer), dt) : m_bots[entry].m_timer;
				if (blend > 0.0f)
				{
					const SlSimdMath::SlVec from = SlSimdMath::SlVec(m_bots[entry].GetPosn()) * blend;
					scale = 1.0f - blend;
					target = from + target * scale;
					scale = scale + blend;
				}
				SlSimdMath::SlVector4 placed = target;
				m_bots[entry].m_position = placed;
				SlSimdMath::SlVector4 current;
				{
					const SePtr<SeNodeBase> node = m_bots[entry].GetNode();
					current = SlSimdMath::SlVec(static_cast<const SeInstanceTransformNode*>(node.Get())->m_world.row[3]);
				}
				const float follow = SeTickRate::FractionOfShare(kFollowShare, dt);
				placed = (SlSimdMath::SlVec(placed) - current) * SlSimdMath::SlVec::Splat(follow) + current;
				// (the lift and the dance are put on the place the next step starts from: scaled as the follow is, they settle
				// where the original's did)
				const float part = follow / kFollowShare;
				placed.Y() += kDanceLift * part;
				const float phase = bobTime * kTwoPi;
				const double size = wave * kWaveSize * part;
				const float sway = static_cast<float>(cosf(phase) * size);
				const float bob = static_cast<float>(sinf(phase) * size);
				bobTime += kWaveStep;
				wave += kWaveStep;
				if (wave > 1.0f)
				{
					wave = 1.0f;
				}
				placed.Y() += bob;
				placed.X() += bob;
				placed.Z() += sway;
				SlSimdMath::SlMatrix4 matrix;
				SlSimdMath::SlVec(scale, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
				SlSimdMath::SlVec(0.0f, scale, 0.0f, 0.0f).Store(matrix.row[1]);
				SlSimdMath::SlVec(0.0f, 0.0f, scale, 0.0f).Store(matrix.row[2]);
				matrix.row[3] = placed;
				SlMatrix4_PreRotateY(&matrix, angle);
				{
					const SePtr<SeNodeBase> node = m_bots[entry].GetNode();
					{
						SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
						target->SetLocalMatrix(matrix);
					}
				}
			}
			m_chainCameraBlock[r] = block;
		}
		if (m_chainTimers[r] > 0.0f)
		{
			const Racer* const racer = RaceHandler::GetCar(r);
			if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote)
			{
				const float left = m_chainTimers[r] - dt;
				m_chainTimers[r] = left;
				if (left <= 0.0f)
				{
					ResetCounters(r, 1);
					RaceHandler::GetCar(racer->m_index)->RequestRacerReaction(HASH_React_Finish1st, 0.0f, 1);
				}
			}
		}
	}

	for (int i = 0; i < m_chainCount; ++i)
	{
		CongaBot* const bot = &m_bots[i];
		const bool idle = bot->GetNode().Get() != 0 && bot->m_collected == 0;
		if (!idle)
		{
			continue;
		}
		SlSimdMath::SlVector4 position = bot->GetPosn();
		const float ground = m_botGround[i];
		if (ground > kNoGround && position.Y() > ground)
		{
			position.Y() -= dt * kSettleRate;
		}
		bot->m_position = position;
		float nearestDistance = kNoRacer;
		const Racer* nearest = 0;
		SlSimdMath::SlVector4 toRacer;
		for (unsigned int k = 0; k < kNumChains; ++k)
		{
			const Racer* const racer = RaceHandler::GetCar(k);
			if (racer == 0)
			{
				continue;
			}
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(racer->GetPhysPosition()) - position;
			const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
			if (distance < kFreeFacingRange && distance < nearestDistance)
			{
				nearestDistance = distance;
				toRacer = offset;
				nearest = racer;
			}
		}
		SlSimdMath::SlMatrix4 matrix;
		if (nearest != 0)
		{
			SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
			SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
			SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
			SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(matrix.row[3]);
			SlMatrix4_PreRotateY(&matrix, atan2f(toRacer.X(), toRacer.Z()));
		}
		else
		{
			const SePtr<SeNodeBase> node = bot->GetNode();
			SlSimdMath::CopyMatrix(matrix, static_cast<const SeInstanceTransformNode*>(node.Get())->m_local);
		}
		const float scale = 1.0f;
		position.Y() += kProbeLift;
		const float phase = bot->m_bobTimer * kTwoPi;
		position.Y() += sinf(phase) * kBobSize;
		SlSimdMath::SlVec(scale, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlSimdMath::SlVec(0.0f, scale, 0.0f, 0.0f).Store(matrix.row[1]);
		SlSimdMath::SlVec(0.0f, 0.0f, scale, 0.0f).Store(matrix.row[2]);
		matrix.row[3] = position;
		{
			const SePtr<SeNodeBase> node = bot->GetNode();
			{
				SeInstanceTransformNode* const target = static_cast<SeInstanceTransformNode*>(node.Get());
				target->SetLocalMatrix(matrix);
			}
		}
	}
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeConga::LoadedInit()
{
	Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeConga::Init()
{
	Reset();
}

void Race_GameTypeConga::HostUpdate(float dt)
{
	const float check = dt + m_botCheckTimer;
	m_botCheckTimer = check;
	if (check > 1.0f)
	{
		m_botCheckTimer = 0.0f;
		int missing = 0;
		for (int i = 0; i < m_chainCount; ++i)
		{
			if (m_bots[i].GetNode().Get() == 0)
			{
				missing |= 1 << i;
			}
		}
		if (missing != 0)
		{
			Race_GameTypeBase::SendNetMessage_RaceModeEvent(0, kModeEvent_CreateBots, missing, 0);
		}
	}
	if (1 < m_goalCount)
	{
		m_goalSwitchTimer -= dt;
		if (m_goalSwitchTimer < 0.0f)
		{
			m_goalSwitchTimer = static_cast<float>(m_TargetZoneSwitchTime);
			int goal;
			do
			{
				goal = static_cast<unsigned char>((RandGame.genrand_u32() & 0xFF) % static_cast<unsigned char>(m_goalCount));
			} while (goal == m_leader);
			Race_GameTypeBase::SendNetMessage_RaceModeEvent(goal, kModeEvent_MoveGoal, 0, 0);
		}
	}
}

void Race_GameTypeConga::UpdateNavigationMarkers()
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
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
		int target = -1;
		float longest = kChainMarkerMinimum;
		for (int j = 0; j < count; ++j)
		{
			const float length = static_cast<float>(m_chainLength[j]);
			if (length > longest && j != i)
			{
				target = j;
				longest = length;
			}
		}
		RacerNavMarker* const marker = static_cast<RacerNavMarker*>(
			racer->m_services.GetService(ServiceHash_RACERNAVMARKER));
		if (marker == 0)
		{
			continue;
		}
		if (target >= 0)
		{
			marker->Enable(1, 0xFFFFFFFF, 1);
			Racer* const leader = RaceHandler::GetCar(target);
			if (leader != 0)
			{
				SlSimdMath::SlVector4 position;
				position = leader->GetPhysPosition();
				marker->SetTargetPosn(position, 0);
				marker->SetTargetRacerID(target);
			}
		}
		else if (m_leader != -1)
		{
			if (m_goals[m_leader].GetNode().Get() != 0)
			{
				marker->Enable(1, 0xFFFFFFFF, 1);
				SlSimdMath::SlVector4 position;
				position = static_cast<const SeInstanceTransformNode*>((m_goals[m_leader].GetNode().Get()))->m_world.row[3];
				position.Y() += kGoalMarkerHeight;
				marker->SetTargetPosn(position, 0);
			}
		}
		else
		{
			marker->Disable(0xFFFFFFFF);
		}
	}
}

void Race_GameTypeConga::DestroyCongaGoals()
{
	for (unsigned int i = 0; i < kNumGoals; ++i)
	{
		CongaGoal* const goal = &m_goals[i];
		if (goal->GetNode().Get() != 0)
		{
			goal->Destroy();
		}
	}
}

void Race_GameTypeConga::MoveGoal(int active)
{
	if (active >= static_cast<int>(sizeof(m_goals) / sizeof(m_goals[0])))  // not in the original: the test
	{
		return;
	}
	if (m_leader != -1)
	{
		if (m_goals[m_leader].GetNode().Get() != 0)
		{
			m_goals[m_leader].GetNode();
			m_goals[m_leader].m_despawnEffect.Start(0.0f);
		}
	}
	for (int i = 0; i < m_goalCount; ++i)
	{
		CongaGoal* const goal = &m_goals[i];
		if (i == active)
		{
			{
				const SePtr<SeNodeBase> node = goal->GetNode();
				SeNodeBase* const goalNode = node.Get();
				goalNode->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			}
			if (goal->GetNode().Get() != 0)
			{
				SlSimdMath::SlVector4 position = static_cast<const SeInstanceTransformNode*>(goal->GetNode().Get())->m_local.row[3];
				goal->m_spawnEffect.Start(0.0f);
				goal->m_spawnEffect.SetParticleSystemWorldTransform(position, 0);
				position.Y() -= kRingDrop;
				goal->m_targetZone.Start(0.0f);
				goal->m_targetZone.SetParticleSystemWorldTransform(position, 0);
			}
		}
		else if (goal->GetNode().Get() != 0)
		{
			{
				const SePtr<SeNodeBase> node = goal->GetNode();
				SeNodeBase* const goalNode = node.Get();
				goalNode->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
			goal->m_targetZone.Stop();
		}
	}
	m_leader = active;
}

unsigned int Race_GameTypeConga::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	if (items == 0)
	{
		return count;
	}
	for (unsigned int i = 0; i < kNumGoals && count < maxItems; ++i)
	{
		CongaGoal* const goal = &m_goals[i];
		const bool visible = goal->GetNode().Get() != 0 && (static_cast<unsigned char>(goal->GetNode().Get()->m_nodeFlags) & SeNodeBaseFlag_Enabled) != 0;
		if (visible)
		{
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			const SePtr<SeNodeBase> node = goal->GetNode();
			item.m_position = static_cast<const SeInstanceTransformNode*>(node.Get())->m_world.row[3];
			++count;
		}
	}
	return count;
}

SlSimdMath::SlVector4 CongaObject::GetPosn()
{
	return m_pNode->m_world.row[3];
}

CongaBot::CongaBot()
{
	SlCollShapeBox* const box = SlCollShapeBox::CreateBox(SlSimdMath::SlVec(2.0f, 1.0f, 2.0f, 0.0f));
	m_pBox = box;
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
	m_phantom.SetName("Conga bot Collision");
	m_phantom.SetShape(m_pBox);
	m_phantom.SetCollisionListener(&m_listener);
	m_phantom.SetCollisionType(CollisionTypes_Trigger | CollisionTypes_Arena);
	m_phantom.SetCollisionFlags(CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Arena);
	m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_Trigger | CollisionTypes_Arena);
	m_phantom.m_pShape->m_collisionFlags = CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Arena;
}

SlSimdMath::SlVector4 CongaBot::GetPosn()
{
	return m_position;
}

void CongaBot::Init(Race_GameTypeBase* game, SePtr<SeInstanceEntityNode> node, SlSimdMath::SlVector4& position, int index)
{
	if (node.Get() == 0)
	{
		return;
	}
	m_pMode = static_cast<Race_GameTypeConga*>(game);
	m_pNode = node;
	m_position = position;
	SeInstanceTransformNode* transform = m_pNode.Get();
	transform->m_bInheritTransforms = 0;
	// identity rows for the world and local matrices
	const float one = 1.0f;
	transform = m_pNode.Get();
	SlSimdMath::SlVec(one, 0.0f, 0.0f, 0.0f).Store(transform->m_world.row[0]);
	SlSimdMath::SlVec(0.0f, one, 0.0f, 0.0f).Store(transform->m_world.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, one, 0.0f).Store(transform->m_world.row[2]);
	SlSimdMath::SlVec(position).Store(transform->m_world.row[3]);
	transform->SignalDirty();
	transform = m_pNode.Get();
	SlSimdMath::SlVec(one, 0.0f, 0.0f, 0.0f).Store(transform->m_local.row[0]);
	SlSimdMath::SlVec(0.0f, one, 0.0f, 0.0f).Store(transform->m_local.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, one, 0.0f).Store(transform->m_local.row[2]);
	SlSimdMath::SlVec(position).Store(transform->m_local.row[3]);
	transform->LocalMatrixChanged();
	m_hostTimer = 0.0f;
	m_index = index;
	m_timer = 0.0f;
	m_unknown708 = 0.0f;
	m_collected = 0;
	m_spin = 0.0f;
	m_owner = -1;
	m_spinSpeed = 0.0f;
	m_listener.m_pNode = node.Get();
	m_listener.m_pOwner = this;
	m_bobTimer = RandGame.genrand_f32(0.0f, 1.0f);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
	m_phantom.SetWorldTransform(m_pNode->m_world);
}

CongaGoal::CongaGoal()
{
	SlCollShapeBox* const box = SlCollShapeBox::CreateBox(SlSimdMath::SlVec(0.5f, 4.0f, 4.0f, 0.0f));
	m_pBox = box;
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
	m_phantom.SetName("Conga goal Collision");
	m_phantom.SetShape(m_pBox);
	m_phantom.SetCollisionListener(&m_listener);
	m_phantom.SetCollisionType(CollisionTypes_Arena);
	m_phantom.SetCollisionFlags(CollisionTypes_Racer | CollisionTypes_Arena);
	m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_Arena);
	m_phantom.m_pShape->m_collisionFlags = CollisionTypes_Racer | CollisionTypes_Arena;
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.AddCollidablePhantom(
			NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, &m_listener, 0, 0,
			NetCollidable::kInvalidUID, 0);
	}
}

// the particle systems destroy themselves (in reverse)
CongaBot::~CongaBot()
{
}

CongaGoal::~CongaGoal()
{
}

void CongaGoal::Init(Race_GameTypeBase* game, SePtr<SeInstanceEntityNode> node, SlSimdMath::SlVector4& position, int index)
{
	if (node.Get() == 0)
	{
		return;
	}
	m_pMode = static_cast<Race_GameTypeConga*>(game);
	m_pNode = node;
	SeInstanceTransformNode* transform = m_pNode.Get();
	transform->m_bInheritTransforms = 0;
	transform = m_pNode.Get();
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(transform->m_world.row[0]);
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(transform->m_world.row[1]);
	SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(transform->m_world.row[2]);
	SlSimdMath::SlVec(position).Store(transform->m_world.row[3]);
	transform->SignalDirty();
	transform = m_pNode.Get();
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(transform->m_local.row[0]);
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(transform->m_local.row[1]);
	SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(transform->m_local.row[2]);
	SlSimdMath::SlVec(position).Store(transform->m_local.row[3]);
	transform->LocalMatrixChanged();
	m_index = index;
	m_active = 1;
	m_listener.m_pNode = node.Get();
	m_listener.m_pOwner = this;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
	m_phantom.SetWorldTransform(node->m_world);
	m_spinSpeed = 0.0f;
	m_spin = 0.0f;
}

Race_GameTypeConga::Race_GameTypeConga()
{
	Race_GameTypeConga::m_TimeLimit = 300;
	Race_GameTypeConga::m_ScoreLimit = 1000;
	Race_GameTypeConga::m_TargetZoneSwitchTime = 90;
	Race_GameTypeConga::m_ScorePerDancer = 100;
	Race_GameTypeConga::m_MultiplierThresh = 5;
	Race_GameTypeConga::m_ScoreMultiplier = 2;
	Race_GameTypeConga::m_MaxChainLength = 32;
	m_finished = 0;
	Reset();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

Race_GameTypeConga::~Race_GameTypeConga()
{
	DestroyCongaBots(-1, -1);
	DestroyCongaGoals();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

void Race_GameTypeConga::CreateGoal(int index)
{
	CongaGoal* const goal = &m_goals[index];
	if (goal->GetNode().Get() != 0)
	{
		goal->Destroy();
	}
	// the track's root is read once, after the first effect is destroyed
	goal->m_targetZone.Destroy();
	SeInstanceNode* const trackRoot = RaceHandler::m_pTrack->m_pRoot.Get();
	goal->m_targetZone.OnInstance(0, "SeDefinitionParticleSystem_CONGA_UFO_TARGETZONE", 0, 1);
	goal->m_targetZone.Reparent(trackRoot);
	goal->m_targetZone.Stop();
	goal->m_spawnEffect.Destroy();
	goal->m_spawnEffect.OnInstance(0, "SeDefinitionParticleSystem_CONGA_UFO_SPAWN_01", 0, 1);
	goal->m_spawnEffect.Reparent(trackRoot);
	goal->m_spawnEffect.Stop();
	goal->m_despawnEffect.Destroy();
	goal->m_despawnEffect.OnInstance(0, "SeDefinitionParticleSystem_CONGA_UFO_DESPAWN_01", 0, 1);
	goal->m_despawnEffect.Reparent(trackRoot);
	goal->m_despawnEffect.Stop();
	const SePtr<SeInstanceEntityNode > instance =
		InstanceModel(SlStringIdHash<84>::Calc("assets/default/gamemodes/scenes/morolianship_entity.mb:se_entity_morolianship.model", kFnvOffsetBasis));
	if (instance.Get() == 0)
	{
		return;
	}
	// the spawn point dropped onto the world below it
	const SeInstanceTransformNode* const spawn = static_cast<const SeInstanceTransformNode*>(m_goalSpawns[index].Get());
	SlSimdMath::SlVector4 position = spawn->m_world.row[3];
	const SlSimdMath::SlVector4 down = SlSimdMath::SlVec(0.0f, -2.5f, 0.0f, 0.0f);
	if (m_ray.RayCast(position, down, CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlSimdMath::SlVector4 hit = m_ray.m_pResults->m_point;
		position.Y() = hit.Y() + 3.0f;
	}
	goal->Init(this, instance, position, index);
	if (m_goalCount > 1)
	{
		const SePtr<SeNodeBase> node = goal->GetNode();
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

void Race_GameTypeConga::CreateBot(int index)
{
	CongaBot* const bot = &m_bots[index];
	if (bot->GetNode().Get() != 0)
	{
		bot->Destroy();
	}
	const SePtr<SeInstanceEntityNode > instance =
		InstanceModel(SlStringIdHash<81>::Calc("assets/default/gamemodes/scenes/morolian_entity.mb:se_entity_root_morolian.model", kFnvOffsetBasis));
	if (instance.Get() != 0)
	{
		// the spawn point dropped onto the world below it
		const SeInstanceTransformNode* const spawn = static_cast<const SeInstanceTransformNode*>(m_botSpawns[index].Get());
		SlSimdMath::SlVector4 position = spawn->m_world.row[3];
		const SlSimdMath::SlVector4 down = SlSimdMath::SlVec(0.0f, -2.5f, 0.0f, 0.0f);
		if (m_ray.RayCast(position, down, CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			const SlSimdMath::SlVector4 hit = m_ray.m_pResults->m_point;
			position.Y() = hit.Y();
		}
		bot->Init(this, instance, position, index);
	}
	// the bot's six particle systems, each parented to the bot's node
	bot->m_hoverGlow.Destroy();
	bot->m_hoverGlow.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_HOVERGLOW", 0, 1);
	bot->m_hoverGlow.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_hoverGlow.Start(0.0f);
	bot->m_pickUpEffect.Destroy();
	bot->m_pickUpEffect.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_PICKUP_01", 0, 1);
	bot->m_pickUpEffect.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_pickUpEffect.Stop();
	bot->m_teleportEffect.Destroy();
	bot->m_teleportEffect.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_TELEPORT_01", 0, 1);
	bot->m_teleportEffect.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_teleportEffect.Stop();
	bot->m_spawnEffect.Destroy();
	bot->m_spawnEffect.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_SPAWN_01", 0, 1);
	bot->m_spawnEffect.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_spawnEffect.Start(0.0f);
	bot->m_stolenEffect.Destroy();
	bot->m_stolenEffect.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_STOLEN_01", 0, 1);
	bot->m_stolenEffect.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_stolenEffect.Stop();
	bot->m_droppedEffect.Destroy();
	bot->m_droppedEffect.OnInstance(0, "SeDefinitionParticleSystem_MOROLIAN_DROPPED_01", 0, 1);
	bot->m_droppedEffect.Reparent(static_cast<SeInstanceNode*>(bot->GetNode().Get()));
	bot->m_droppedEffect.Stop();
}

CongaObject::~CongaObject()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_phantom);
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager
			.RemoveCollidablePhantom(NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, &m_listener, 0);
	}
	// the phantom, the listener and the node pointer destroy themselves
}

void Race_GameTypeConga::ModeUpdate(float dt)
{
	if (m_resetFlag != 0)
	{
		for (int i = 0; i < m_goalCount; ++i)
		{
			CreateGoal(i);
		}
		m_resetFlag = 0;
	}
	if (!Network_IsNetworkGame() || Network_AmIHost())
	{
		HostUpdate(dt);
	}
	UpdateNavigationMarkers();
	for (unsigned int i = 0; i < kNumBots; ++i)
	{
		CongaBot* const bot = &m_bots[i];
		if (bot->GetNode().Get() != 0)
		{
			bot->Update(dt);
		}
	}
	if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
	{
		UpdateHud(dt);
	}
}

void Race_GameTypeConga::CreateCongaBots(int mask)
{
	for (int i = 0; i < m_chainCount; ++i)
	{
		if ((mask & (1 << i)) != 0)
		{
			CreateBot(i);
		}
	}
}

void Race_GameTypeConga::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	switch (event)
	{
	case kModeEvent_Drop:
		Drop(racer, value);
		break;
	case eRaceModeEvent_GameWon:
		Completed();
		break;
	case kModeEvent_MoveGoal:
		MoveGoal(racer);
		break;
	case kModeEvent_PickUp:
		Collect(racer, value);
		break;
	case kModeEvent_Steal:
		ReParent(racer, value);
		break;
	case kModeEvent_CreateBots:
		if (racer == 0)
		{
			UnparentBots(value);
			CreateCongaBots(value);
		}
		else
		{
			DestroyCongaBots(value, extra);
		}
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

// 0x00793B90 folded into Race_GameTypeTilt::UpdateCurrentPositions on PC (identical code)
void Race_GameTypeConga::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions == 0)
	{
		return;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const RacerStats* const stats = RaceHandler::GetCar(i)->m_pRacerStats;
		const int score = stats->m_score;
		const int bonus = static_cast<int>(stats->m_laps);
		positions[i].m_racer = i;
		positions[i].m_key = static_cast<float>(score + bonus);
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}
