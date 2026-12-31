#include "SeCore/Common/SeTickRate.h"
#include "Message.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "WeaponObject_Blast.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "RacePosition.h"
#include "SlMaths/Common/SlSimd.h"
#include "WeaponType.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StateBase.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RaceDirector.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "AIWeaponsManager.h"
#include "WeaponObject.h"
#include "WeaponObject_RCHomingMissile.h"
#include "WeaponObject_Rocket.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <float.h>
#include <math.h>

namespace
{
	const unsigned int kKind_LocalAim = 67;

	const unsigned int kMaxThreats = 5;

	const float kLockTime = 2.0f;
	const float kLockRange = 100.0f;

	const float kFireAngle = 0.17453292f;   // 10 degrees

	const float kCoolingDownScore = 0.1f;

	const unsigned int kRacerFlags_NoWeapons = 0x0E000000;
	const float kHumanRange = 300.0f;

	const float kBlastLookAhead = 50.0f;
}

WeaponBehaviourBase::~WeaponBehaviourBase()
{
}

// messages go to the manager's state machine
void WeaponsBehaviourManager::OnMsg(Message* message)
{
	m_stateMachine.OnMsg(message);
}

void WeaponsBehaviourManager::Reset()
{
	m_stateMachine.Flush();
}

void WeaponBehaviourBase::OnMsg(Message*)
{
}

void WeaponsBehaviourManager::Update()
{
	Racer* const self = m_pRacer;
	if (self->IsInPreRaceState() == 0)
	{
		return;
	}
	if (RaceHandler::GetIsFinished(m_pRacer->m_index))
	{
		return;
	}
	if ((m_pRacer->m_statusController.m_activeStatusMask & kRacerFlags_NoWeapons) != 0)
	{
		return;
	}

	StateMachine* const machine = &m_stateMachine;
	const StateBase* const state = machine->m_pCurrent;
	const StateID current = state != 0 ? state->m_id : StateID_None;
	float closest = FLT_MAX;
	bool nearHuman = true;
	bool active = true;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		Racer* const mine = m_pRacer;
		if (racer == 0 || racer == mine || racer->IsPlayerRacer() == 0)
		{
			continue;
		}
		const float along = mine->m_lineTracker.GetTrackDistTo(&racer->m_lineTracker);
		if (fabsf(along) < closest)
		{
			closest = along;
		}
	}
	if (RaceHandler::m_iNumActiveRacers <= 0 || (closest > 0.0f && closest > kHumanRange))
	{
		nearHuman = false;
	}
	else if (closest < 0.0f && closest < -kHumanRange)
	{
		nearHuman = false;
	}
	if (m_pRacer->IsUnderAiControl() && !nearHuman)
	{
		active = false;
	}

	Inventory* const inventory = m_pInventory;
	if (inventory->GetNumUsedSlots() > 0)
	{
		StateID wanted = StateID_None;
		for (int slot = 0; slot < m_pInventory->GetNumUsedSlots(); ++slot)
		{
			switch (m_pInventory->GetWeaponInSlot(slot))
			{
			case kWPN_ROCKET:
			case kWPN_ROCKET_ALT:
			case kWPN_ARENA_ROCKET:
			case kWPN_TORPEDO:
			case kWPN_TORPEDO_ALT:
			case kWPN_ARENA_TORPEDO:
			case kWPN_ROCKET_ALLSTAR:
			case KWPN_RC_HOMING_MISSILE:
				wanted = StateID_WeaponBehaviourHomingRocket;
				break;
			case kWPN_1ST_PLACE_ATTACK_PROJECTILE:
				wanted = StateID_WeaponBehaviourBees;
				active = true;
				break;
			case kWPN_NON_HOMING_ROCKET:
			case kWPN_NON_HOMING_ROCKET_ALT:
			case kWPN_ARENA_NON_HOMING_ROCKET:
			case kWPN_WATER_ICE_CANNON:
			case kWPN_AIR_ICE_CANNON:
				wanted = StateID_WeaponBehaviourNonHomingRocket;
				break;
			case kWPN_FLIPPY:
			case kWPN_FLIPPY_ALT:
				wanted = StateID_WeaponBehaviourFlippyMissile;
				break;
			case kWPN_ALLSTAR:
				wanted = StateID_WeaponBehaviourAllStar;
				active = true;
				break;
			case kWPN_BOOST:
				wanted = StateID_WeaponBehaviourBoost;
				active = true;
				break;
			case kWPN_SHIELD:
			case kWPN_SUPER_GLOVE:
				wanted = StateID_WeaponBehaviourShield;
				active = true;
				break;
			case kWPN_MINE:
			case kWPN_MINE_ALLSTAR:
				wanted = StateID_WeaponBehaviourMine;
				active = true;
				break;
			case kWPN_FIREWORK:
				wanted = StateID_WeaponBehaviourFirework;
				break;
			case kWPN_BLAST:
			case kWPN_BLAST_ALLSTAR:
				wanted = StateID_WeaponBehaviourBlast;
				active = true;
				break;
			case kWPN_WARP:
				wanted = StateID_WeaponBehaviourUFO;
				break;
			default:
				break;
			}
		}
		if (wanted != StateID_None && (current != wanted || current == StateID_None))
		{
			machine->ReqGoto(wanted);
		}
	}
	if (!active)
	{
		const StateBase* const now = machine->m_pCurrent;
		if ((now != 0 ? now->m_id : StateID_None) != StateID_WeaponBehaviourBlast)
		{
			return;
		}
	}
	machine->OnUpdate();
}

WeaponBehaviourBase::WeaponBehaviourBase()
	: m_heldTime(0.0f)
{
	m_unknown30 = 0;
	m_unknown34 = 0;
	m_unknown38 = 0;
	m_pRacer = 0;
	m_pInventory = 0;
	m_pSetup = 0;
	m_launchSetting = 0;
}

void WeaponBehaviourBase::OnUpdate()
{
	m_heldTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_heldTime;
	for (int slot = 0; slot < m_pInventory->GetNumUsedSlots(); ++slot)
	{
		m_pInventory->GetWeaponInSlot(slot);
	}
	if (m_slotSpent != 0)
	{
		ProcessMachineStateChanges();
	}
}

int WeaponBehaviourBase::UpdateBlockWeapon()
{
	unsigned int count = 0;
	WeaponObject* threats[kMaxThreats];
	RaceHandler::m_pWorld->m_pWeaponManager->GetClosestWeaponsTargetedAtPlayer(m_pRacer, threats, kMaxThreats, count);
	for (unsigned int i = 0; i != count; ++i)
	{
		WeaponObject* const weapon = threats[i];
		if (WeaponObject::IsTypeRocket(weapon->m_type) != 0 &&
			weapon->m_pRocket->CanBeCancelled())
		{
			return 1;
		}
		if (weapon->m_type == KWPN_RC_HOMING_MISSILE &&
			weapon->m_pRCVehicle->IsChasing() != 0)
		{
			return 1;
		}
	}
	return 0;
}

void WeaponBehaviourBase::UpdateExcludedPlayers(int ignoreCoolingDown)
{
	m_launchSetting = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == m_pRacer)
		{
			continue;
		}
		bool ignore;
		if (m_pSetup->m_canTargetHumans == 0 && !racer->IsUnderAiControl())
		{
			ignore = true;
		}
		else if (m_pSetup->m_canTargetAI == 0 && racer->IsUnderAiControl())
		{
			ignore = true;
		}
		else if (ignoreCoolingDown != 0 && racer->IsRacerCoolDownActive() != 0)
		{
			ignore = true;
		}
		else
		{
			unsigned int count = 0;
			WeaponObject* threats[kMaxThreats];
			RaceHandler::m_pWorld->m_pWeaponManager->GetClosestWeaponsTargetedAtPlayer(m_pRacer, threats, kMaxThreats, count);
			ignore = count != 0;
		}
		if (ignore)
		{
			m_launchSetting |= 1u << (static_cast<unsigned int>(racer->m_index));
		}
	}
}

int WeaponBehaviourBase::GetNumRacersNearMe(float ahead, float radius)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(m_pRacer->GetPhysPosition());
	if (ahead != 0.0f)
	{
		NavRacingLineLocation location;
		float along = 0.0f;
		m_pRacer->m_lineTracker.GetPointDownRacingLine(ahead, &location, &along, 0, 0);
		location.m_across = 0.5f;
		centre = SlSimdMath::SlVec(location.LocalToWorld()->m_position);
	}
	float distances[RaceHandler::kMaxRacers];
	int inRange = 0;
	for (int i = 0; i != count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer == m_pRacer)
		{
			distances[i] = 0.0f;
			continue;
		}
		const float squared = SlSimdMath::LengthSq3(SlSimdMath::SlVec(racer->GetPhysPosition()) - SlSimdMath::SlVec(centre)).X();
		distances[i] = squared;
		if (radius * radius >= squared)
		{
			++inRange;
		}
	}
	return inRange;
}

int WeaponBehaviourBase::GetNumRacersNearMeTrackSpace(float offset, float range)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	Racer* const self = m_pRacer;
	float distances[RaceHandler::kMaxRacers];
	int inRange = 0;
	for (int i = 0; i != count; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer == self)
		{
			distances[i] = 0.0f;
			continue;
		}
		const float to = racer->m_lineTracker.GetTrackDist() + offset;
		const float distance = fabsf(self->m_lineTracker.GetTrackDistTo(to));
		distances[i] = distance;
		if (range >= distance)
		{
			++inRange;
		}
	}
	return inRange;
}

void WeaponBehaviourBase::OnReset()
{
	m_heldTime = 0.0f;
	m_unknown30 = 0;
	m_aimOffset = 0;
	m_unknown34 = 0;
	m_fireDelay = 0.0f;
	m_unknown38 = 0;
	m_slot = 0;
	m_pTarget = 0;
	m_maxHoldTime = 10.0f;
	m_aimState = kAim_None;
	m_fired = kFire_Undecided;
	m_aimStraight = 0;
	m_followUp = 0;
	m_launchSetting = 0;
}

void WeaponBehaviourAllStar::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	UseWeapon(0, 1, 0);
}

void WeaponBehaviourBase::OnEnter()
{
	const WeaponsBehaviourManager* const owner = static_cast<const WeaponsBehaviourManager*>(GetOwnerObject());
	Racer* const racer = owner->m_pRacer;
	m_pRacer = racer;
	m_pInventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	m_pSetup = owner->m_pProfile;
	OnReset();
	m_slotSpent = 0;
	const int weapon = m_pInventory->GetWeaponInSlot(m_slot);
	m_launchSetting = 0;
	if (weapon == -1)
	{
		m_slotSpent = 1;
	}
}

int WeaponBehaviourBase::ForceFireWeapon()
{
	if (m_heldTime > m_maxHoldTime)
	{
		if (m_pTarget == 0)
		{
			UpdateExcludedPlayers(1);
		}
		return 1;
	}
	return 0;
}

// ConsiderDefensiveUse decided yes (kFire_Yes): the ignored racers are rebuilt and the weapon goes.
int WeaponBehaviourBase::UseWeaponDefensively()
{
	if (m_fired == kFire_Yes)
	{
		UpdateExcludedPlayers(1);
		return 1;
	}
	return 0;
}

int WeaponBehaviourBase::CheckAngleToTarget(float limit, Racer* target)
{
	using namespace SlSimdMath;
	if (target == 0)
	{
		return 0;
	}
	const float along = m_pRacer->m_lineTracker.GetTrackDistTo(&target->m_lineTracker);
	const SlVector4 from = m_pRacer->GetPhysPosition();
	const SlVector4 direction = Normalise3(SlVec(target->GetPhysPosition()) - SlVec(from));
	SlVec heading;
	if (m_pRacer->IsDrifting() != 0)
	{
		heading = Normalise3(SlVec(m_pRacer->GetLinVelocity()));
	}
	else
	{
		heading = SlVec(m_pRacer->GetPhysicsBody()->m_worldTransform.row[2]);
	}
	if (along < 0.0f)
	{
		heading = SlVec::Zero() - heading;
	}
	const SlVec cosine = Dot3(heading, SlVec(direction));
	const float clamped = cosine.X() < -1.0f ? -1.0f : (cosine.X() > 1.0f ? 1.0f : cosine.X());
	return fabsf(acosf(clamped)) < limit;
}

void WeaponBehaviourBase::UseWeapon(unsigned int backwards, unsigned int, unsigned int keepSlot)
{
	Inventory* const inventory = m_pInventory;
	inventory->m_selectedSlot[inventory->m_context] = m_slot;
	Racer* const target = m_pTarget;
	using namespace SlSimdMath;
	if (target != 0)
	{
		SlVector4 point = target->GetPhysPosition();
		if (static_cast<int>(m_aimStraight) == 0)
		{
			const float targetAcross = m_pTarget->m_lineTracker.m_location.m_across;
			const SlVec side(m_pTarget->m_lineTracker.m_location.m_acrossDirection);
			const float apart = targetAcross - m_pRacer->m_lineTracker.m_location.m_across;
			if (apart < 0.0f)
			{
				m_aimOffset = m_aimOffset * -1.0f;
			}
			point = SlVec::Splat(m_aimOffset) * side + SlVec(point);
		}
		SlVector4 aim = Normalise3(SlVec(point) - m_pRacer->GetPhysPosition());
		if (m_id == kKind_LocalAim)
		{
			aim = InverseRotate(SlVec(aim), m_pRacer->GetPhysicsBody()->m_shapeTransform);
		}
		else if (backwards != 0)
		{
			aim = SlVec::Zero() - SlVec(aim);
		}
		m_pRacer->SetOverrideWeaponLaunchDirection(1, aim);
	}
	else
	{
		m_pRacer->SetOverrideWeaponLaunchDirection(0, g_SlVector4_Zero);
	}
	(m_pRacer)->m_launchSetting = static_cast<int>(m_launchSetting);
	if (GameManager::m_GameConfig.m_pEvent == 0 || GameManager::m_GameConfig.m_pEvent->m_nameHash != HASH_ApprovalsViewer)
	{
		RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.UpdateLauncher(m_pRacer, 1, 0, 1, backwards, backwards);
	}
	if (m_pInventory->GetNumShotsInSlot(m_slot) <= 1 && keepSlot == 0)
	{
		m_slotSpent = 1;
	}
	m_fired = kFire_Undecided;
	if (m_followUp != 0)
	{
		m_aimState = kAim_Fire;
		return;
	}
	m_aimState = kAim_None;
	m_pTarget = 0;
}

void WeaponBehaviourBase::ConsiderDefensiveUse(float chance)
{
	if (UpdateBlockWeapon() == 0 || m_fired != kFire_Undecided)
	{
		return;
	}
	if (RandGame.genrand_f32(0.0f, 1.0f) < chance)
	{
		m_fired = kFire_Yes;
		m_aimState = kAim_Fire;
		return;
	}
	m_fired = kFire_No;
}

Racer* WeaponBehaviourBase::GetBestTarget(ProjectileAimingSetup* ahead, ProjectileAimingSetup* behind, float& aimOffset,
	unsigned int& aimStraight, unsigned int)
{
	using namespace SlSimdMath;
	Racer* best = 0;
	const SlVec from(m_pRacer->GetPhysPosition());
	float bestScore = -FLT_MAX;
	float bestNearness = 1.0f;
	unsigned int bestAhead = 1;
	UpdateExcludedPlayers(1);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == m_pRacer || (m_launchSetting & (1u << static_cast<unsigned int>(racer->m_index))) != 0)
		{
			continue;
		}
		const SlVec offset = SlVec(racer->GetPhysPosition()) - from;
		const float distance = Sqrt(LengthSq3(offset)).X();
		const SlVector4 direction = Normalise3(offset);
		const float along = m_pRacer->m_lineTracker.GetTrackDistTo(&racer->m_lineTracker);
		SlVec heading(m_pRacer->GetPhysicsBody()->m_worldTransform.row[2]);
		if (along < 0.0f && behind == 0)
		{
			continue;
		}
		const ProjectileAimingSetup* setup = ahead;
		if (along < 0.0f)
		{
			setup = behind;
		}
		if (setup == 0)
		{
			continue;
		}
		const float minDist = setup->m_minDistFire;
		const float maxDist = setup->m_maxDistFire;
		float nearness = (distance - minDist) / (maxDist - minDist);
		if (nearness < 0.0f)
		{
			nearness = 0.0f;
		}
		else if (nearness > 1.0f)
		{
			nearness = 1.0f;
		}
		float score = (1.0f - nearness) * setup->m_distanceMultiplier + 0.0f;
		if (along < 0.0f)
		{
			heading = SlVec::Zero() - heading;
		}
		const float limit = static_cast<float>(setup->m_hitConeAngle * kDegreesToRadians);
		const float cosine = Dot3(heading, SlVec(direction)).X();
		const float clamped = cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine);
		const float angle = fabsf(acosf(clamped));
		if (angle < limit)
		{
			score = (1.0f - angle / limit) * setup->m_coneMultiplier + score;
		}
		score = RaceHandler::m_RaceDirector.GetAggroValue(racer->m_index) * m_pSetup->m_nonHomingMissile.m_aggroMultiplier + score;
		if (racer->IsRacerCoolDownActive() != 0)
		{
			score = kCoolingDownScore;
		}
		if (bestScore < score)
		{
			bestScore = score;
			best = racer;
			bestNearness = nearness;
			bestAhead = !(along < 0.0f);
		}
	}
	if (best == 0)
	{
		return 0;
	}

	aimOffset = 0.0f;
	const ProjectileAimingSetup* const setup = bestAhead ? ahead : behind;
	if (setup != 0)
	{
		const float straightChance = (setup->m_hitProbabilityMinDist - setup->m_hitProbabilityMaxDist) * bestNearness +
			setup->m_hitProbabilityMaxDist;
		if (RandGame.genrand_f32(0.0f, 1.0f) <= straightChance && best->IsRacerCoolDownActive() == 0)
		{
			aimStraight = 1;
		}
		else
		{
			aimStraight = 0;
			aimOffset = setup->m_maxMissDist - setup->m_minMissDist;
			aimOffset = RandGame.genrand_f32(0.0f, 1.0f) * aimOffset;
			aimOffset = aimOffset + setup->m_minMissDist;
		}
		if ((m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) == 0)
		{
			const float followUpChance = best->IsUnderAiControl() ? setup->m_followUpComputer : setup->m_followUpHuman;
			if (RandGame.genrand_f32(0.0f, 1.0f) < followUpChance)
			{
				m_followUp = 1;
			}
		}
	}
	best->SetRacerCoolDown(best->IsUnderAiControl() ? m_pSetup->m_aiLaunchCoolDownTime
		: m_pSetup->m_humanLaunchCoolDownTime);
	return best;
}

void WeaponBehaviourHomingRocket::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_homingMissile.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_homingMissile.m_maxTimeBeforeUse;
}

void WeaponBehaviourHomingRocket::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_homingMissile.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_Tracking:
	{
		const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		if (ahead > kLockRange)
		{
			lock->m_weaponLock.m_pTarget = 0;
		}
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_aimTimer < 0.0f)
		{
			m_aimState = kAim_Fire;
			::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		}
		return;
	}
	case kAim_Fire:
	{
		// fire: hold the rocket while the target is behind
		unsigned int hold = 1;
		bool behind = false;
		if (m_pTarget != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
			behind = ahead < 0.0f;
		}
		if (!behind)
		{
			if (m_fired != kFire_Yes)
			{
				hold = 0;
			}
			else
			{
				UpdateExcludedPlayers(1);
			}
		}
		UseWeapon(hold, 0, 0);
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
		}
		else if (m_followUp != 0)
		{
			const float delay = RandGame.genrand_f32(0.1f, 0.4f);
			m_heldTime = 0.0f;
			m_fireDelay = delay;
			return;
		}
		const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_homingMissile.m_minTimeBeforeUse;
		m_heldTime = 0.0f;
		m_fireDelay = delay;
		return;
	}
	default:
		break;
	}

	AIProfile_Weapons* const setup = m_pSetup;
	Racer* const target = GetBestTarget(&setup->m_homingMissile.m_forwards,
		&setup->m_homingMissile.m_backwards,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	m_pTarget = target;
	if (target != 0)
	{
		m_aimState = kAim_Tracking;
		m_aimTimer = kLockTime;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}

void WeaponBehaviourMine::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_mine.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_mine.m_maxTimeBeforeUse;
}

void WeaponBehaviourMine::OnMsg(Message* message)
{
	Racer* const racer = m_pRacer;
	if (racer->IsInPreRaceState() == 0 || m_pRacer->m_pRacerStats->GetIsMyRaceComplete() != 0 || message == 0)
	{
		return;
	}
	const float draw = RandGame.genrand_f32(0.0f, 1.0f);
	float chance;
	switch (message->m_id)
	{
	case MSG_HIT_TRANSFORM:
		chance = m_pSetup->m_mine.m_transformGateProbabilityDrop;
		break;
	case MSG_HIT_BOOST:
		chance = m_pSetup->m_mine.m_boostProbabilityDrop;
		break;
	case MSG_HIT_WEAPONPOD:
		chance = m_pSetup->m_mine.m_weaponPodProbabilityDrop;
		break;
	default:
		return;
	}
	if (draw <= chance)
	{
		UseWeapon(0, 0, 0);
	}
}

void WeaponBehaviourMine::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_mine.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_FollowBehind:
	{
		if (m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker) < 0.0f || UpdateBlockWeapon() != 0)
		{
			m_aimState = kAim_DropNow;
			return;
		}
		m_pTarget->GetPhysPosition();
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (!(m_aimTimer < 0.0f))
		{
			return;
		}
		m_aimState = kAim_Fire;
		::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		return;
	}
	case kAim_DropNow:
		UseWeapon(0, 0, 0);
		OnReset();
		return;
	case kAim_Fire:
		if (m_pTarget != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
			Message* const warning = ::MessageManager::Send(MSG_SET_AI_WEAPONFIRED, 0, m_pTarget, 0, 1);
			warning->m_incomingWeapon.m_pShooter = m_pRacer;
			if (ahead < 0.0f)
			{
				UseWeapon(0, 0, 0);
				return;
			}
		}
		UseWeapon(UseWeaponDefensively() ? 0 : 1, 0, 0);
		return;
	default:
		break;
	}

	// no target yet: drop at once half the time, else look for one behind
	if (!(RandGame.genrand_f32(0.0f, 1.0f) < 0.5f))
	{
		m_aimState = kAim_DropNow;
		return;
	}
	m_pTarget = GetBestTarget(&m_pSetup->m_mine.m_forwards, 0,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	if (m_pTarget != 0)
	{
		m_aimTimer = kLockTime;
		m_aimState = kAim_FollowBehind;
		return;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}

void WeaponBehaviourNonHomingRocket::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_nonHomingMissile.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_nonHomingMissile.m_maxTimeBeforeUse;
}

void WeaponBehaviourNonHomingRocket::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_nonHomingMissile.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_Tracking:
	{
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		bool fire = m_aimTimer < 0.0f;
		if (!fire)
		{
			if (m_fired == kFire_Yes)
			{
				UpdateExcludedPlayers(1);
				fire = true;
			}
			else
			{
				fire = CheckAngleToTarget(kFireAngle, m_pTarget) != 0;
			}
		}
		if (fire)
		{
			m_aimState = kAim_Fire;
			::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		}
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
			return;
		}
		if (m_aimState == kAim_Fire &&
			CheckAngleToTarget(kFireAngle, m_pTarget) == 0)
		{
			m_aimState = kAim_None;
		}
		return;
	}
	case kAim_Fire:
	{
		// fire, warning the target; held while the target is behind
		unsigned int hold = 1;
		bool behind = false;
		Racer* const target = m_pTarget;
		if (target != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&target->m_lineTracker);
			Message* const warning = ::MessageManager::Send(MSG_SET_AI_WEAPONFIRED, 0, target, 0, 1);
			warning->m_incomingWeapon.m_pShooter = m_pRacer;
			behind = ahead < 0.0f;
		}
		if (!behind)
		{
			if (m_fired != kFire_Yes)
			{
				hold = 0;
			}
			else
			{
				UpdateExcludedPlayers(1);
			}
		}
		UseWeapon(hold, 0, 0);
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
		}
		else if (m_followUp != 0)
		{
			const float delay = RandGame.genrand_f32(0.1f, 0.3f);
			m_heldTime = 0.0f;
			m_aimState = kAim_Fire;
			m_fireDelay = delay;
			return;
		}
		OnReset();
		return;
	}
	default:
		break;
	}

	AIProfile_Weapons* const setup = m_pSetup;
	Racer* const target = GetBestTarget(&setup->m_nonHomingMissile.m_forwards,
		&setup->m_nonHomingMissile.m_backwards,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	m_pTarget = target;
	if (target != 0)
	{
		m_aimState = kAim_Tracking;
		m_aimTimer = kLockTime;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}

void WeaponBehaviourBoost::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_boostMinTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_boostMaxTimeBeforeUse;
}

void WeaponBehaviourBoost::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_boostDefensiveSkill);
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}
	if (m_pSetup->m_boostOnlyUseWhenBehindTargetDistance != 0 &&
		!(RaceHandler::m_RaceDirector.GetDistanceFromTargetDistance(m_pRacer->m_index) < 0.0f))
	{
		if (m_heldTime > m_maxHoldTime)
		{
			if (m_pTarget == 0)
			{
				UpdateExcludedPlayers(1);
			}
		}
		else
		{
			if (m_fired != kFire_Yes)
			{
				return;
			}
			UpdateExcludedPlayers(1);
		}
	}
	UseWeapon(0, 0, 0);
}

void WeaponBehaviourShield::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_shieldMinTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_shieldMaxTimeBeforeUse;
}

void WeaponBehaviourShield::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_shieldDefensiveSkill);
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}
	const int nearby = GetNumRacersNearMeTrackSpace(0.0f, m_pSetup->m_shieldUseOtherCarsMaxDist);
	const AIProfile_Weapons* const setup = m_pSetup;
	const int minimum = setup->m_shieldMinCarsForUse;
	if (nearby >= minimum)
	{
		const float share = static_cast<float>(nearby - minimum) / static_cast<float>(setup->m_shieldMaxCarsForUse - minimum);
		const float chance = (setup->m_shieldUseProbabilityMaxCars - setup->m_shieldUseProbabilityMinCars) * share +
			setup->m_shieldUseProbabilityMinCars;
		const float draw = RandGame.genrand_f32(0.0f, 1.0f);
		if (!(chance <= draw))
		{
			UseWeapon(0, 0, 0);
			return;
		}
		OnReset();
	}
	if (m_maxHoldTime > m_heldTime)
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}
	else if (m_pTarget == 0)
	{
		UpdateExcludedPlayers(1);
	}
	UseWeapon(0, 0, 0);
}

void WeaponBehaviourFlippyMissile::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_flippyMissile.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_flippyMissile.m_maxTimeBeforeUse;
}

void WeaponBehaviourFlippyMissile::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_flippyMissile.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_Tracking:
	{
		const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		if (ahead > kLockRange)
		{
			lock->m_weaponLock.m_pTarget = 0;
		}
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_aimTimer < 0.0f)
		{
			m_aimState = kAim_Fire;
			::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		}
		return;
	}
	case kAim_Fire:
	{
		// fire: hold the rocket while the target is behind
		unsigned int hold = 1;
		bool behind = false;
		if (m_pTarget != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
			behind = ahead < 0.0f;
		}
		if (!behind)
		{
			if (m_fired != kFire_Yes)
			{
				hold = 0;
			}
			else
			{
				UpdateExcludedPlayers(1);
			}
		}
		UseWeapon(hold, 0, 0);
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
		}
		else if (m_followUp != 0)
		{
			const float delay = RandGame.genrand_f32(0.1f, 0.4f);
			m_heldTime = 0.0f;
			m_fireDelay = delay;
			return;
		}
		const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_flippyMissile.m_minTimeBeforeUse;
		m_heldTime = 0.0f;
		m_fireDelay = delay;
		return;
	}
	default:
		break;
	}

	AIProfile_Weapons* const setup = m_pSetup;
	Racer* const target = GetBestTarget(&setup->m_flippyMissile.m_forwards,
		&setup->m_flippyMissile.m_backwards,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	m_pTarget = target;
	if (target != 0)
	{
		m_aimState = kAim_Tracking;
		m_aimTimer = kLockTime;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}

void WeaponBehaviourUFO::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_ufo.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_ufo.m_maxTimeBeforeUse;
}

void WeaponBehaviourUFO::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_ufo.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_Tracking:
	{
		const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		if (ahead > kLockRange)
		{
			lock->m_weaponLock.m_pTarget = 0;
		}
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_aimTimer < 0.0f)
		{
			m_aimState = kAim_Fire;
			::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		}
		return;
	}
	case kAim_Fire:
	{
		// fire: hold the rocket while the target is behind
		unsigned int hold = 1;
		bool behind = false;
		if (m_pTarget != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&m_pTarget->m_lineTracker);
			behind = ahead < 0.0f;
		}
		if (!behind)
		{
			if (m_fired != kFire_Yes)
			{
				hold = 0;
			}
			else
			{
				UpdateExcludedPlayers(1);
			}
		}
		UseWeapon(hold, 0, 0);
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
		}
		else if (m_followUp != 0)
		{
			const float delay = RandGame.genrand_f32(0.1f, 0.4f);
			m_heldTime = 0.0f;
			m_fireDelay = delay;
			return;
		}
		const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_ufo.m_minTimeBeforeUse;
		m_heldTime = 0.0f;
		m_fireDelay = delay;
		return;
	}
	default:
		break;
	}

	AIProfile_Weapons* const setup = m_pSetup;
	Racer* const target = GetBestTarget(&setup->m_ufo.m_forwards,
		&setup->m_ufo.m_backwards,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	m_pTarget = target;
	if (target != 0)
	{
		m_aimState = kAim_Tracking;
		m_aimTimer = kLockTime;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}

void WeaponBehaviourBees::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_beesMinTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_beesMaxTimeBeforeUse;
}

void WeaponBehaviourBees::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_beesDefensiveSkill);
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}
	const float draw = RandGame.genrand_f32(0.0f, 1.0f);
	unsigned int hold = 1;
	if (RaceHandler::m_pRacePositions[0].m_racer != m_pRacer->m_index)
	{
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
			UseWeapon(1, 0, 0);
			return;
		}
		if (draw <= m_pSetup->m_beesAttackFirstPlaceProbability)
		{
			hold = 0;
		}
	}
	UseWeapon(hold, 0, 0);
}

void WeaponBehaviourBlast::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_blastMinTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_blastMaxTimeBeforeUse;
	m_pActiveBlast = 0;
	m_aimState = kAim_None;
}

void WeaponBehaviourBlast::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_blastDefensiveSkill);
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	WeaponObject* weapon = m_pActiveBlast;
	if (weapon != 0 && weapon->m_pBlast->m_state == WeaponObject_Blast::StateType_Finished)
	{
		m_slotSpent = 1;
		m_pActiveBlast = 0;
		m_aimState = kAim_None;
		return;
	}

	switch (m_aimState)
	{
	case kBlast_Launch:
		break;
	case kBlast_Fuse:
		if (weapon == 0)
		{
			Racer* const racer = m_pRacer;
			if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0)
			{
				weapon = RaceHandler::m_pWorld->m_pWeaponManager->GetActiveWeapon(kWPN_BLAST_ALLSTAR, racer);
			}
			else
			{
				weapon = RaceHandler::m_pWorld->m_pWeaponManager->GetActiveWeapon(kWPN_BLAST, racer);
			}
			m_pActiveBlast = weapon;
			if (weapon != 0)
			{
				m_aimTimer = RandGame.genrand_f32(1.0f, weapon->m_pBlast->m_pSetup->m_boostTotal);
				const int longFuse = m_pSetup->m_blastLongFuse > 1.0;
				if (RandGame.genrand_f32(0.0f, static_cast<float>(longFuse)) == 0.0f)
				{
					return;
				}
				m_aimTimer = m_pActiveBlast->m_pBlast->m_pSetup->m_boostTotal + 3.0f;
				return;
			}
			m_aimTimer = -1.0f;
			return;
		}
		else
		{
			const float fuse = m_aimTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			m_aimTimer = fuse;
			if (fuse < 0.0f)
			{
				const unsigned int type = weapon->m_type;
				if ((type == kWPN_BLAST || type == kWPN_BLAST_ALLSTAR) && weapon->m_pOwnerRacer == m_pRacer)
				{
					weapon->m_pBlast->SendDetonateRequest(1);
				}
				m_slotSpent = 1;
				m_pActiveBlast = 0;
				m_aimState = kAim_None;
			}
			return;
		}
	default:
		m_aimState = kBlast_Launch;
		return;
	}

	const int nearby = GetNumRacersNearMe(kBlastLookAhead, m_pSetup->m_blastUseCarDistance);
	const AIProfile_Weapons* const setup = m_pSetup;
	if (nearby >= setup->m_blastMinCarsForUse)
	{
		const int minimum = setup->m_blastMinCarsForUse;
		const float share = static_cast<float>(nearby - minimum) / static_cast<float>(setup->m_blastMaxCarsForUse - minimum);
		const float chance = (setup->m_blastUseProbabilityMaxCars - setup->m_blastUseProbabilityMinCars) * share +
			setup->m_blastUseProbabilityMinCars;
		// (the original's chance an update, 60 a second, by the time)
		if (RandGame.genrand_f32(0.0f, 1.0f) <= SeTickRate::FractionOfShare(chance, SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime))
		{
			UseWeapon(0, 0, 1);
			m_aimState = kBlast_Fuse;
		}
	}
	if (m_heldTime > m_maxHoldTime)
	{
		if (m_pTarget == 0)
		{
			UpdateExcludedPlayers(1);
		}
	}
	else
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}
	UseWeapon(0, 0, 1);
	m_aimState = kBlast_Fuse;
}

void WeaponBehaviourFirework::OnReset()
{
	WeaponBehaviourBase::OnReset();

	const float delay = RandGame.genrand_f32(0.0f, 2.0f) + m_pSetup->m_firework.m_minTimeBeforeUse;
	m_heldTime = 0.0f;
	m_fireDelay = delay;
	m_maxHoldTime = m_pSetup->m_firework.m_maxTimeBeforeUse;
}

void WeaponBehaviourFirework::OnUpdate()
{
	WeaponBehaviourBase::OnUpdate();
	ConsiderDefensiveUse(m_pSetup->m_firework.m_defensiveSkill);
	if (m_pSetup == 0)
	{
		return;
	}
	if (!(m_heldTime > m_fireDelay))
	{
		if (m_fired != kFire_Yes)
		{
			return;
		}
		UpdateExcludedPlayers(1);
	}

	switch (m_aimState)
	{
	case kAim_Tracking:
	{
		Message* const lock = ::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1);
		lock->m_weaponLock.m_pTarget = m_pTarget;
		lock->m_weaponLock.m_aimOffset = m_aimOffset;
		lock->m_weaponLock.m_aimStraight = m_aimStraight;
		m_aimTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		bool fire = m_aimTimer < 0.0f;
		if (!fire)
		{
			if (m_fired == kFire_Yes)
			{
				UpdateExcludedPlayers(1);
				fire = true;
			}
			else
			{
				fire = CheckAngleToTarget(kFireAngle, m_pTarget) != 0;
			}
		}
		if (fire)
		{
			m_aimState = kAim_Fire;
			::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, m_pRacer, 0, 1)->m_weaponLock.m_pTarget = 0;
		}
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
			return;
		}
		if (m_aimState == kAim_Fire &&
			CheckAngleToTarget(kFireAngle, m_pTarget) == 0)
		{
			m_aimState = kAim_None;
		}
		return;
	}
	case kAim_Fire:
	{
		// fire, warning the target; held while the target is behind
		unsigned int hold = 1;
		bool behind = false;
		Racer* const target = m_pTarget;
		if (target != 0)
		{
			const float ahead = m_pRacer->m_lineTracker.GetTrackDistTo(&target->m_lineTracker);
			Message* const warning = ::MessageManager::Send(MSG_SET_AI_WEAPONFIRED, 0, target, 0, 1);
			warning->m_incomingWeapon.m_pShooter = m_pRacer;
			behind = ahead < 0.0f;
		}
		if (!behind)
		{
			if (m_fired != kFire_Yes)
			{
				hold = 0;
			}
			else
			{
				UpdateExcludedPlayers(1);
			}
		}
		UseWeapon(hold, 0, 0);
		if (m_fired == kFire_Yes)
		{
			UpdateExcludedPlayers(1);
		}
		else if (m_followUp != 0)
		{
			const float delay = RandGame.genrand_f32(0.1f, 0.3f);
			m_heldTime = 0.0f;
			m_aimState = kAim_Fire;
			m_fireDelay = delay;
			return;
		}
		OnReset();
		return;
	}
	default:
		break;
	}

	AIProfile_Weapons* const setup = m_pSetup;
	Racer* const target = GetBestTarget(&setup->m_firework.m_forwards,
		&setup->m_firework.m_backwards,
		m_aimOffset, m_aimStraight, ForceFireWeapon());
	m_pTarget = target;
	if (target != 0)
	{
		m_aimState = kAim_Tracking;
		m_aimTimer = kLockTime;
	}
	if (ForceFireWeapon() != 0)
	{
		m_aimState = kAim_Fire;
	}
}
