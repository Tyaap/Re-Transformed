#include "Inventory.h"
#include "RaceDirector.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SuMTRand.h"
#include "Libraries/Race/Source/AIProfile.h"
#include "MessageManager.h"
#include "Libraries/Race/Source/RacingGame/Message.h"

#include "SlPhysics/Common/Shared/SlRcListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "BehaviourBase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "ServiceList.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameInfo.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "StateMachine.h"
#include "Libraries/Race/Source/RacingGame/RacerHandOfGod.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The race director: the opponent profiles of the current game (its profile table with eleven profiles,
// each naming its character), the rival racer and the rival's profile slot (found on first use from the
// rival character), and an aggression value per racer. An AI racer's opponent index follows its position
// among the AI (the game type may remap it); for a human racer it counts down from the number of racers.
// Members are read raw.
// OnStop forgets the game, empties the messages of the ten weapons behaviour managers (0x6C bytes each)
// and resets them, empties its own and drops the catch-up list (its count, through a call that is empty
// in this build).
// SetCurrentGame finds the game's profile (by hash) after the tunables are exposed; for each of
// the eleven opponent profiles it keeps the profile's weapon list, shares what is left of 1 between
// the list entries without a weight, clears the profile's field and this opponent's counters, and picks
// the opponent's catch-up value by the profile's kind (the first kind or none uses the list's or the
// profile's value, the second kind one of two others). Every weapons behaviour manager is reset with a
// scale of 1, and message 0x13 tells everyone.
// The catchup ("rubber band"). Per racer: the time in the race, the progress along the race (0..1 of the
// laps' length), the resulting skill (also written to the racer), the track marker timer, the top speed in
// m/s and the weapon behaviour block (0x6C bytes: racer, inventory, AI weapon setup).
// Per opponent profile slot: the current node of the profile's catchup chain (node a distance, the time /
// distance to the next node, the next node, the shortcut chance, the weapon setup), the progress at which
// the next node is taken, the band cool-down and the distance change between the nodes.
// The bands (GetCatchupBandSkill) keep per racer the band list, the band and the time in it.
// Each racer's skill comes from its opponent profile: the target racer the profile names (best human, the
// humans' average, the next racer, the racer in front or behind, the leader or the best AI), the distance
// to it (stored as the racer's aggro), the profile's min / mid / max skill for the drive mode (12 * mode),
// the band skill and, when a human is close, the cap; an AI racer ahead of its target's band slows to
// between the max - mid and max - min skill (over 40 m when its target is faster, 100 m otherwise). Debug
// switches can force the director on, clamp the AI skill, force the shortest racing line or switch the AI
// weapons off.
// Construction: each racer's weapon behaviour manager is a message receiver with the behaviours' state
// machine (named "AIWeaponsBehaviour") and no racer, inventory or setup yet; it is its own owner. The
// director owns ten of them.

static const unsigned int k_HASH_HUMANAVERAGE = Hash("HumanAverage");                     // 0x00C49F3C
static const unsigned int k_HASH_BESTHUMAN = Hash("BestHuman");                           // 0x00C49F40
static const unsigned int k_HASH_BESTAI = Hash("BestAI");                                 // 0x00C49F44
static const unsigned int k_HASH_SPREADOUT = Hash("SpreadOut");                           // 0x00C49F48
static const unsigned int k_HASH_AIINFRONT = Hash("AIInFront");                           // 0x00C49F4C
static const unsigned int k_HASH_AIBEHIND = Hash("AIBehind");                             // 0x00C49F50
static const unsigned int k_HASH_TIME = Hash("Time");                                     // 0x00C49F54
static const unsigned int k_HASH_RACEPERCENTAGE = Hash("RacePercentage");                 // 0x00C49F58
static const unsigned int k_HASH_LOCAL = Hash("Local");                                   // 0x00C49F5C
static const unsigned int k_HASH_FIRSTPLACE = Hash("FirstPlace");                         // 0x00C49F60
static const unsigned int k_HASH_RIVAL = Hash("Rival");                                   // 0x00C49F64

namespace
{
	const int kNumProfiles = 11;
	const double kAggroPositiveScale = 100.0;
	const double kAggroNegativeScale = 50.0;

	const unsigned int kNumManagers = 10;

	const int kGameMode_Catchup = static_cast<int>(HASH_Versus);
	const float kMarkerTime = 10.0f;
	const float kNoDistance = FLT_MAX;
}

void* RaceDirector::m_ExposedGroupHandle;                                             // 0x00C49E98  the debug group ExposeValues adds
char RaceDirector::m_ExposedGroupName[64];                                       // 0x00C49EA0

int RaceDirector::ms_bDebugRender;                                              // 0x00C49EE0  "Race Director Debug"
int RaceDirector::ms_bDisableAIWeapons;                                         // 0x00C49EE4  "Disable AI Weapons"
int RaceDirector::ms_bForceClampAISkill;                                        // 0x00C49EE8  "Force Clamp AI Skill"
int RaceDirector::ms_bForceAIShortestRoute;                                       // 0x00C49EEC  "Force AI Shortest Route"
int RaceDirector::ms_bForceRunRaceDirector;                                                 // 0x00C49EF0  "Force Run"
int RaceDirector::ms_bDisableAroundHumanClamp;                                  // 0x00C49EF4  "Disable Around Human Clamp"
float RaceDirector::ms_fMinSkill = 1.0f;                                       // 0x00B87F7C
float RaceDirector::ms_fMaxSkill = 1.5f;                                       // 0x00B8803C

WeaponsBehaviourManager::WeaponsBehaviourManager()
{
	m_pProfile = 0;
	m_pInventory = 0;
	m_pRacer = 0;
	m_stateMachine.m_pOwnerObject = this;
	m_stateMachine.SetName("AIWeaponsBehaviour");
	m_stateMachine.Flush();
}

RaceDirector::RaceDirector()
{
	RaceDirector::m_ExposedGroupHandle = 0;
	m_rival = -1;
	m_rivalProfile = -1;
	memset(m_markerTimer, 0, sizeof(m_markerTimer));
}

RaceDirector::~RaceDirector()
{
}

int RaceDirector::GetOpponentIndex(int index)
{
	const Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return -1;
	}
	if (m_rival != -1 && m_rivalProfile == -1)
	{
		const AIProfile_Game* const game = m_pGame;
		for (int i = 0; i < kNumProfiles; ++i)
		{
			const AIProfile_Opponent* const profile = game->m_pOpponents->m_opponents[i];
			if (profile != 0 && profile->m_hash == static_cast<unsigned int>(k_HASH_RIVAL))
			{
				m_rivalProfile = i;
			}
		}
	}
	int opponent = RaceHandler::GetPositionAI(index, m_rival);
	if (m_rivalProfile != -1 && index == m_rival)
	{
		return m_rivalProfile;
	}
	++opponent;
	if (RaceHandler::m_pGameType != 0)
	{
		opponent = RaceHandler::m_pGameType->GetAIOpponentIndex(opponent);
	}
	if (racer->IsUnderAiControl())
	{
		return opponent;
	}
	if (index <= 0)
	{
		return index;
	}
	return RaceHandler::m_iNumActiveRacers - index;
}

AIProfile_Opponent* RaceDirector::GetOpponentProfileForRacer(int index)
{
	const int opponent = GetOpponentIndex(index);
	const AIProfile_Game* const game = m_pGame;
	if (game == 0 || opponent < 0 || opponent >= RaceHandler::m_iNumActiveRacers)
	{
		return 0;
	}
	return game->m_pOpponents->m_opponents[opponent];
}

// OnMsg: message 0x2D (a racer hit by another) puts the hit racer in a weapon cool-down from the attacker's
// weapon setup (or the first racer's when there is no attacker): a human's cool-down or an AI racer's.
// ExposeValues adds the debug switches to the connection listener (stubs).
void RaceDirector::OnMsg(Message* message)
{
	if (message->m_id != MSG_SET_COOLDOWN_EFFECT || message->m_racerHit.m_pVictim == 0)
	{
		return;
	}
	const bool human = !message->m_racerHit.m_pVictim->IsUnderAiControl();
	const Racer* const attacker = message->m_racerHit.m_pAttacker;
	const unsigned int block = attacker == 0 ? 0 : static_cast<unsigned int>(attacker->m_index);
	const AIProfile_Weapons* const setup = m_weaponManagers[block].m_pProfile;
	if (setup == 0)
	{
		return;
	}
	if (human)
	{
		message->m_racerHit.m_pVictim->SetRacerCoolDown(setup->m_humanHitCoolDownTime);
	}
	else
	{
		message->m_racerHit.m_pVictim->SetRacerCoolDown(setup->m_aiHitCoolDownTime);
	}
}

float RaceDirector::GetCatchupBandSkill(const AIProfile_Opponent* profile, int mode, int racer, float dt, float distance)
{
	const AIProfile_CatchupZoneContainer* list = profile->m_pZones[mode];
	const AIProfile_CatchupZoneContainer* const& own = m_pNodes[racer]->m_pZones[mode];
	if (own != 0)
	{
		list = own;
	}
	if (list != m_pBandLists[racer])
	{
		m_pBands[racer] = 0;
		m_pBandLists[racer] = list;
	}
	if (list == 0)
	{
		return 0.0f;
	}
	const AIProfile_CatchupZone*& band = m_pBands[racer];
	float& time = m_bandTimes[racer];
	time = time + dt;
	if (band != 0 && (distance < band->m_zoneStartDistance || band->m_zoneEndDistance < distance))
	{
		band = 0;
		time = 0.0f;
	}
	if (band == 0 && list->m_startDistance <= distance && distance <= list->m_endDistance)
	{
		band = list->m_pFirstZone;
		while (band != 0 && (distance < band->m_zoneStartDistance || band->m_zoneEndDistance < distance))
		{
			band = band->m_pNextZone;
		}
		time = 0.0f;
	}
	if (band != 0 && (band->m_maxTimeInZone < 0.0f || time < band->m_maxTimeInZone))
	{
		return band->m_skillBonus;
	}
	return 0.0f;
}

float RaceDirector::GetRawAggro(int index)
{
	return m_aggro[index];
}

float RaceDirector::GetAggroValue(int index)
{
	float aggro = 0.0f;
	const float value = m_aggro[index];
	if (0.0f < value)
	{
		aggro = static_cast<float>(value / kAggroPositiveScale);
	}
	else if (0.0f > value)
	{
		aggro = static_cast<float>(value / kAggroNegativeScale);
	}
	if (!RaceHandler::GetCar(index)->IsUnderAiControl())
	{
		return 1.0f;
	}
	if (aggro < -1.0f)
	{
		return -1.0f;
	}
	if (aggro > 1.0f)
	{
		return 1.0f;
	}
	return aggro;
}

void RaceDirector::OnStop()
{
	m_pGame = 0;
	for (unsigned int i = 0; i < kNumManagers; ++i)
	{
		::MessageManager::DeleteMessagesFor(&m_weaponManagers[i]);
		m_weaponManagers[i].Reset();
	}
	::MessageManager::DeleteMessagesFor(this);
	SlPhysicsManager::ms_pConnectionListener->RemoveGroup(m_ExposedGroupName, m_ExposedGroupHandle);
	m_ExposedGroupHandle = 0;
}

void RaceDirector::ExposeValues()
{
	sprintf(m_ExposedGroupName, "Race Director");
	if (m_ExposedGroupHandle != 0 || SlPhysicsManager::ms_pConnectionListener == 0)
	{
		return;
	}
	m_ExposedGroupHandle = SlPhysicsManager::ms_pConnectionListener->AddGroup(m_ExposedGroupName, 0, 0, 0, 3);
	if (m_ExposedGroupHandle == 0)
	{
		return;
	}
	SlRcListener* const listener = SlPhysicsManager::ms_pConnectionListener;
	listener->AddExposedBool(m_ExposedGroupHandle, "Race Director Debug", &RaceDirector::ms_bDebugRender, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Force Run", &RaceDirector::ms_bForceRunRaceDirector, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Disable AI Weapons", &RaceDirector::ms_bDisableAIWeapons, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Force AI Shortest Route", &RaceDirector::ms_bForceAIShortestRoute, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Force Clamp AI Skill", &RaceDirector::ms_bForceClampAISkill, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedFloat(m_ExposedGroupHandle, "Force AI Min Skill", &RaceDirector::ms_fMinSkill, 0.0f, 2.0f, 0.01f, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedFloat(m_ExposedGroupHandle, "Force AI Max Skill", &RaceDirector::ms_fMaxSkill, 0.0f, 2.0f, 0.01f, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Force Hand Of God On", &RacerHandOfGod::ms_bForceHandOfGodOn, 1, 0);
	SlPhysicsManager::ms_pConnectionListener->AddExposedBool(m_ExposedGroupHandle, "Disable Around Human Clamp", &RaceDirector::ms_bDisableAroundHumanClamp, 1, 0);
}

void RaceDirector::SetCurrentGame(unsigned int hash)
{
	ExposeValues();
	m_pGame = static_cast<AIProfile_Game*>(AIProfileManager::FindByHash(AIProfileManager::ms_pGame, hash));
	const AIProfile_Game* const game = m_pGame;
	if (game != 0)
	{
		for (unsigned int n = 0; n < kNumProfiles; ++n)
		{
			AIProfile_Opponent* const profile = m_pGame->m_pOpponents->m_opponents[n];
			if (profile == 0)
			{
				continue;
			}
			m_pNodes[n] = profile->m_pFirstSegment;
			float share = 1.0f;
			unsigned int unweighted = 0;
			for (const AIProfile_CatchupSegment* entry = profile->m_pFirstSegment; entry != 0; entry = entry->m_pNextSegment)
			{
				if (entry->m_percentage > 0.0f)
				{
					share = share - entry->m_percentage;
					if (0.0f > share)
					{
						share = 0.0f;
					}
				}
				else
				{
					++unweighted;
				}
			}
			if (profile->m_pFirstSegment != 0 && unweighted != 0)
			{
				profile->m_defaultSegmentPercentage = share / static_cast<float>(unweighted);
			}
			profile->m_shortestRouteTimer = 0;
			m_pBands[n] = 0;
			m_bandCooldown[n] = 0.0f;
			m_pBandLists[n] = 0;
			m_nodeDelta[n] = 0.0f;
			m_raceTime[n] = 0.0f;
			m_progress[n] = 0.0f;
			m_markerTimer[n] = 0.0f;
			const int kind = profile->m_segmentType;
			const AIProfile_Opponent* const current = m_pGame->m_pOpponents->m_opponents[n];
			float value;
			if (kind == k_HASH_TIME || kind == 0)
			{
				value = m_pNodes[n]->m_time <= 0.0f ? current->m_defaultSegmentTime : m_pNodes[n]->m_time;
			}
			else if (kind == k_HASH_RACEPERCENTAGE)
			{
				value = m_pNodes[n]->m_percentage <= 0.0f ? current->m_defaultSegmentPercentage : m_pNodes[n]->m_percentage;
			}
			else
			{
				continue;
			}
			m_nextNodeAt[n] = value;
		}
	}
	for (unsigned int i = 0; i < kNumManagers; ++i)
	{
		m_skill[i] = 1.0f;
		m_weaponManagers[i].Reset();
	}
	::MessageManager::Send(MSG_RACE_DIRECTOR_PROFILE_SET, 0, 0, 4, 1);
}

void RaceDirector::UpdateCatchup(float dt)
{
	if (m_pGame == 0 || Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return;
	}
	if (ms_bForceRunRaceDirector == 0 &&
		!(RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing &&
			(RaceHandler::m_eRaceType == ::eRaceType_Race || static_cast<int>(RaceHandler::m_pCurrentGame->m_mode) == kGameMode_Catchup)))
	{
		return;
	}

	const float raceLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength * static_cast<float>(RaceHandler::m_iNumLaps);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		float distance = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
		if (distance < 0.0f)
		{
			distance = 0.0f;
		}
		else if (raceLength < distance)
		{
			distance = raceLength;
		}
		m_progress[i] = distance / raceLength;
	}

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int opponent = GetOpponentIndex(i);
		if (opponent == -1)
		{
			continue;
		}
		m_raceTime[i] = dt + m_raceTime[i];
		float cooldown = m_bandCooldown[opponent] - dt;
		m_bandCooldown[opponent] = cooldown;
		if (cooldown < 0.0f)
		{
			cooldown = 0.0f;
		}
		m_bandCooldown[opponent] = cooldown;

		// how far through the race (or the race time) the profile's chain is measured by
		AIProfile_Opponent* const profile = m_pGame->m_pOpponents->m_opponents[opponent];
		float progress = m_progress[i];
		if (profile->m_racePercentageTracker == k_HASH_FIRSTPLACE)
		{
			progress = m_progress[RaceHandler::m_pRacePositions[0].m_racer];
		}
		else if (profile->m_racePercentageTracker == k_HASH_BESTHUMAN)
		{
			progress = m_progress[RaceHandler::GetBestHumanRacer()];
		}
		const int progressTime = k_HASH_TIME;
		const int progressDistance = k_HASH_RACEPERCENTAGE;
		float bandOffset = 0.0f;
		if (profile->m_segmentBlendTime != 0.0f)
		{
			bandOffset = (m_nodeDelta[opponent] / profile->m_segmentBlendTime) * m_bandCooldown[opponent];
		}
		bool advance = false;
		if (profile->m_segmentType == progressTime || profile->m_segmentType == 0)
		{
			progress = m_raceTime[i];
			advance = true;
		}
		else if (profile->m_segmentType == progressDistance)
		{
			advance = true;
		}
		if (advance && m_nextNodeAt[opponent] < progress)
		{
			const AIProfile_CatchupSegment* const node = m_pNodes[opponent];
			if (node != 0 && node->m_pNextSegment != 0)
			{
				const AIProfile_CatchupSegment* const next = node->m_pNextSegment;
				const float nodeDistance = node->m_distance;
				m_pNodes[opponent] = next;
				m_nodeDelta[opponent] = nodeDistance - next->m_distance;
				m_bandCooldown[opponent] = profile->m_segmentBlendTime;
			}
			const AIProfile_CatchupSegment* const current = m_pNodes[opponent];
			const int kind = profile->m_segmentType;
			if (kind == progressTime || kind == 0)
			{
				const float step = current->m_time >= 0.0f ? current->m_time : profile->m_defaultSegmentTime;
				m_nextNodeAt[opponent] = step + m_nextNodeAt[opponent];
			}
			else if (kind == progressDistance)
			{
				const float step = current->m_percentage >= 0.0f ? current->m_percentage : profile->m_defaultSegmentPercentage;
				m_nextNodeAt[opponent] = step + m_nextNodeAt[opponent];
			}
		}

		// the racer this one is measured against
		int target = -1;
		const int position = RaceHandler::GetCurrentPosition(racer->m_index);
		const int targetKind = profile->m_targetPlayer;
		if (targetKind == k_HASH_BESTHUMAN || targetKind == k_HASH_HUMANAVERAGE)
		{
			target = RaceHandler::GetBestHumanRacer();
			if (target == -1)
			{
				target = RaceHandler::GetBestAIRacer();
			}
		}
		else if (targetKind == k_HASH_SPREADOUT)
		{
			target = i + 1;
			if (target >= RaceHandler::m_iNumActiveRacers)
			{
				target = i;
			}
		}
		else if (targetKind == k_HASH_AIINFRONT || targetKind == k_HASH_AIBEHIND)
		{
			const RacePosition* const other = targetKind == k_HASH_AIINFRONT
				? RaceHandler::GetRacerInFront(position, 0, 1)
				: RaceHandler::GetRacerBehind(position, 0, 1);
			if (other != 0)
			{
				target = other->m_racer;
			}
		}
		else if (targetKind == k_HASH_FIRSTPLACE)
		{
			target = RaceHandler::m_pRacePositions[0].m_racer;
		}
		else if (targetKind == k_HASH_BESTAI)
		{
			target = RaceHandler::GetBestAIRacer();
		}

		const int mode = racer->m_driveMode;
		float maxSkill = profile->m_skills[mode].m_max;
		float midSkill = profile->m_skills[mode].m_min;
		float minSkill = profile->m_skills[mode].m_default;
		const float topSpeed = RaceHandler::GetCar(i)->m_topSpeedMph * kMphToMetresPerSecond;
		float skill;
		if (target == -1)
		{
			skill = minSkill;
			if (!racer->IsUnderAiControl())
			{
				skill = 1.0f;
			}
		}
		else
		{
			float bandDistance = kNoDistance;
			if (m_pGame != 0)
			{
				const AIProfile_CatchupSegment* const node = m_pNodes[opponent];
				bandDistance = (node != 0 ? node->m_distance : kNoDistance) + bandOffset;
			}
			CatchupPayload& message = ::MessageManager::Send(MSG_SET_AI_CATCHUP, 0,
				RaceHandler::GetCar(i), 0, 1)->m_catchup;
			message.m_pAbilities = profile->m_pAbilities;
			float& aggro = m_aggro[i];
			if (targetKind == k_HASH_HUMANAVERAGE)
			{
				float sum = 0.0f;
				float count = 0.0f;
				for (int j = 0; j < 10; ++j)
				{
					Racer* const other = RaceHandler::GetCar(j);
					if (other != 0 && other != racer && !other->IsUnderAiControl())
					{
						sum = racer->m_pRacerStats->GetRaceDistanceInMetresTo(RaceHandler::GetCar(j)) + sum;
						count = count + 1.0f;
					}
				}
				aggro = count != 0.0f ? sum / count : racer->m_pRacerStats->GetRaceDistanceInMetresTo(RaceHandler::GetCar(target));
			}
			else
			{
				aggro = racer->m_pRacerStats->GetRaceDistanceInMetresTo(RaceHandler::GetCar(target));
			}
			const float gap = aggro - bandDistance;
			message.m_flags = 0;
			if (targetKind == k_HASH_SPREADOUT)
			{
				const int humans = RaceHandler::GetNumHumanRacers();
				float drop;
				if (profile->m_defaultSegmentTime < m_raceTime[i])
				{
					drop = static_cast<float>(i - humans) * 0.03f;
				}
				else
				{
					maxSkill = maxSkill + 0.5f;
					drop = static_cast<float>(i - humans) * 0.06f;
				}
				maxSkill = maxSkill - drop;
			}
			const float targetDistance = aggro;
			maxSkill = GetCatchupBandSkill(profile, mode, i, dt, targetDistance) + maxSkill;
			if (ms_bDisableAroundHumanClamp == 0)
			{
				for (int j = 0; j < 10; ++j)
				{
					Racer* const other = RaceHandler::GetCar(j);
					if (other == 0 || other == racer || other->IsUnderAiControl())
					{
						continue;
					}
					float distance = targetDistance;
					if (j != target)
					{
						distance = racer->m_pRacerStats->GetRaceDistanceInMetresTo(RaceHandler::GetCar(j));
					}
					if (profile->m_aroundHumanBehindDistance < distance && distance < profile->m_aroundHumanAheadDistance)
					{
						if (profile->m_aroundHumanSkill < maxSkill)
						{
							maxSkill = profile->m_aroundHumanSkill;
						}
						break;
					}
				}
			}
			const AIProfile_CatchupZone* const band = m_pBands[i];
			if (band != 0)
			{
				const float cap = band->m_maxSkill;
				if (!(maxSkill < cap))
				{
					maxSkill = cap;
				}
				if (!(cap > midSkill))
				{
					midSkill = cap;
				}
				if (!(cap > minSkill))
				{
					minSkill = cap;
				}
			}
			if (!racer->IsUnderAiControl())
			{
				message.m_flags |= 0x22;
				message.m_speedLimit = kNoDistance;
				skill = 1.0f;
			}
			else if (gap < 0.0f)
			{
				message.m_flags |= 0x22;
				message.m_speedLimit = kNoDistance;
				skill = maxSkill;
			}
			else
			{
				const float targetSpeed = RaceHandler::GetCar(target)->GetVehicleSpeedMps();
				const float mySpeed = RaceHandler::GetCar(i)->GetVehicleSpeedMps();
				const float high = maxSkill - midSkill;
				const float low = maxSkill - minSkill;
				const float slowFrom = profile->m_tolerance;
				if (!(mySpeed - targetSpeed > 0.0f))
				{
					float slow = low + ((high - low) / ((profile->m_tolerance + 40.0f) - slowFrom)) * (gap - slowFrom);
					if (slow < low)
					{
						slow = low;
					}
					else if (high < slow)
					{
						slow = high;
					}
					skill = maxSkill - slow;
					message.m_flags |= 2;
				}
				else
				{
					const float slow = low + ((high - low) / ((profile->m_tolerance + 100.0f) - slowFrom)) * (gap - slowFrom);
					message.m_flags = 0;
					if (slow < low)
					{
						skill = maxSkill - low;
					}
					else if (!(slow > high))
					{
						skill = maxSkill - slow;
					}
					else
					{
						skill = maxSkill - high;
					}
				}
				message.m_speedLimit = kNoDistance;
			}
		}

		const int forceShortest = ms_bForceAIShortestRoute;
		if (ms_bForceClampAISkill != 0 && racer->IsUnderAiControl())
		{
			if (ms_fMaxSkill < ms_fMinSkill)
			{
				ms_fMaxSkill = ms_fMinSkill;
			}
			if (skill < ms_fMinSkill)
			{
				skill = ms_fMinSkill;
			}
			else if (ms_fMaxSkill < skill)
			{
				skill = ms_fMaxSkill;
			}
		}

		// now and then an AI racer takes the shortest racing line
		float& shortcutTimer = profile->m_shortestRouteTimer;
		if (shortcutTimer >= 0.0f)
		{
			shortcutTimer = shortcutTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		bool takeShortcut = forceShortest != 0;
		if (!takeShortcut && shortcutTimer < 0.0f)
		{
			shortcutTimer = profile->m_pickShortestRouteTime;
			const AIProfile_CatchupSegment* const node = m_pNodes[opponent];
			const float chance = node->m_shortestRouteProbability >= 0.0f ? node->m_shortestRouteProbability : profile->m_pickShortestRouteProbability;
			takeShortcut = RandGame.genrand_f32(0.0f, 1.0f) < chance;
		}
		// (an AI racer that is not a remote one)
		if (takeShortcut && (racer->IsUnderAiControl()) &&
			racer->IsLocallyControlled())
		{
			racer->m_lineTracker.SelectShortestRacingLineFromCurrentLink(0xFFFFFFFF, 0x280);
		}

		// a "no catchup" track marker holds the racer at full skill for ten seconds
		BehaviourBase* const behaviour = static_cast<BehaviourBase*>(racer->m_stateMachine.m_pCurrent);
		if (behaviour != 0)
		{
			float& marker = m_markerTimer[i];
			if (marker > 0.0f)
			{
				marker = marker - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
			if (behaviour->CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_NoCatchup, 0) != 0 && marker <= 0.0f)
			{
				marker = kMarkerTime;
			}
			if (marker > 0.0f)
			{
				skill = 1.0f;
			}
		}

		m_skill[i] = skill;
		racer->m_gameTypeSpeedMul = skill;
		m_weaponManagers[i].m_pRacer = racer;
		m_weaponManagers[i].m_pInventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		if ((racer->m_statusController.m_activeStatusMask & 0x40) != 0)
		{
			m_weaponManagers[i].m_pProfile = profile->m_pWeaponsAllStar;
		}
		else
		{
			AIProfile_Weapons* setup = m_pNodes[opponent]->m_pWeapons;
			if (setup == 0)
			{
				setup = profile->m_pWeapons;
			}
			m_weaponManagers[i].m_pProfile = setup;
		}
		m_topSpeed[i] = topSpeed;
	}

	if (ms_bDisableAIWeapons == 0)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			m_weaponManagers[i].Update();
		}
	}
}

void RaceDirector::OnUpdate(float dt)
{
	UpdateCatchup(dt);
}
