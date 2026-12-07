#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponTargetAquisition.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// What a homing weapon locks on to (a WeaponObject holds one by value, its m_targetting): how long after launch it may search
// (negative: always), the lock range, the blocking distance, the owner weapon, a target handed over from outside (taken at the next
// check), the current target (set through OnChangeTarget, which also tells the launch group and the weapon's racing line), up to
// 12 racers to ignore, up to 12 racers that evaded it and a timer that paces the search/validity checks of Update.

namespace
{
	const int kMaxIgnore = 12;

	const float kBoostGrace = 0.16f;

	const int kMaxGroup = 3;
}

// ChangeLaunchGroupTargetting shares a target change with the other live weapons of the same
// launch (the owner's weapons of the launch group, at most three): a racer is added to (0) or
// taken off (1) their ignore lists. SetIgnoreRacers adds every racer the launch flags (a bit per
// racer) name to this ignore list, and a named racer that was the launch's chosen target is no
// longer it.

void WeaponTargetAquisition::Initialise(WeaponObject* weapon, unsigned int mode)
{
	m_searchTime = 300.0f;
	m_pWeapon = weapon;
	m_blockingDistance = 1.0f;
	m_lockCount = 0;
	m_canRetarget = 1;
	m_maxLockDistance = 100.0f;
	SlSimdMath::SlVec(g_SlVector4_ZAxis).Store(m_forward);
	m_minLockDistance = 0.0f;
	m_pTarget = 0;
	m_pPendingTarget = 0;
	m_lockTime = 4.0f;
	m_targetPending = 0;
	m_forwardTargeting = 1;
	m_updateInterval = 0.08f;
	m_evadedTarget = 0;
	m_dropWhenPassed = 1;
	m_numEvaded = 0;
	m_updateTimer = 0.0f;
	m_distanceMode = mode;
	m_pEvaded[0] = 0;
	m_pEvaded[1] = 0;
	m_pEvaded[2] = 0;
	m_pEvaded[3] = 0;
	m_pEvaded[4] = 0;
	m_pEvaded[5] = 0;
	m_pEvaded[6] = 0;
	m_pEvaded[7] = 0;
	m_pEvaded[8] = 0;
	m_pEvaded[9] = 0;
	m_pEvaded[10] = 0;
	m_pEvaded[11] = 0;
	m_pIgnored[0] = 0;
	m_pIgnored[1] = 0;
	m_pIgnored[2] = 0;
	m_pIgnored[3] = 0;
	m_pIgnored[4] = 0;
	m_pIgnored[5] = 0;
	m_pIgnored[6] = 0;
	m_pIgnored[7] = 0;
	m_pIgnored[8] = 0;
	m_pIgnored[9] = 0;
	m_pIgnored[10] = 0;
	m_pIgnored[11] = 0;
}

// GetIsInBlockingDistance: see WeaponObject_Rocket's, which has the same name.
// Member names are descriptive (the original's symbols name only the functions).
int WeaponTargetAquisition::GetIsInBlockingDistance() const
{
	if (m_pWeapon != 0 && m_pTarget != 0)
	{
		using namespace SlSimdMath;
		if (!(LengthSq3(SlVec(m_pWeapon->m_position) - SlVec(m_pTarget->GetPhysPosition())).X() > m_blockingDistance * m_blockingDistance))
		{
			return 1;
		}
	}
	return 0;
}

int WeaponTargetAquisition::IsBlockedForLockOn(Racer* racer, unsigned int& reason)
{
	if (racer == 0)
	{
		return 1;
	}

	if (racer->IsBoosting())
	{
		const float elapsed = racer->GetBoostTimeElapsedSinceLastBoostStart();
		if (elapsed > 0.0f && elapsed < kBoostGrace)
		{
			reason = 0;
			return 1;
		}
	}
	return static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask & ::status_AllStar) == 1;
}

float WeaponTargetAquisition::CalcDistanceToTarget(Racer* racer)
{
	if (racer != 0 && m_pWeapon != 0)
	{
		if (m_distanceMode == 0)
		{
			using namespace SlSimdMath;
			const SlVec target = racer->GetPhysPosition();
			return Sqrt(LengthSq3(target - SlVec(m_pWeapon->m_pOwnerRacer->GetPhysPosition()))).X();
		}

		NavRacingLineTracker* const tracker = &m_pWeapon->m_tracker;
		if (tracker != 0)
		{
			float distance = tracker->GetTrackDistToMetres(&racer->m_lineTracker);
			if (m_forwardTargeting == 0)
			{
				distance = -distance;
			}
			return distance;
		}
	}
	return 0.0f;
}

int WeaponTargetAquisition::HasBeenEvaded(Racer* racer)
{
	for (int i = 0; i < m_numEvaded; ++i)
	{
		if (m_pEvaded[i] == racer)
		{
			return 1;
		}
	}
	return 0;
}

void WeaponTargetAquisition::AddIgnoreRacer(Racer* racer)
{
	for (int i = 0; i < kMaxIgnore; ++i)
	{
		if (m_pIgnored[i] == racer)
		{
			return;
		}
	}

	for (int i = 0; i < kMaxIgnore; ++i)
	{
		if (m_pIgnored[i] == 0)
		{
			m_pIgnored[i] = racer;
			return;
		}
	}
}

int WeaponTargetAquisition::ShouldIgnoreRacer(Racer* racer)
{
	for (int i = 0; i < kMaxIgnore; ++i)
	{
		if (m_pIgnored[i] == racer)
		{
			return 1;
		}
	}
	return 0;
}

void WeaponTargetAquisition::ChangeLaunchGroupTargetting(Racer* racer, unsigned int remove)
{
	WeaponObject* const own = m_pWeapon;
	if (own == 0)
	{
		return;
	}
	int count = 0;
	WeaponObject* group[kMaxGroup];
	RaceHandler::m_pWorld->m_pWeaponManager
		->GetActiveWeaponsFromLaunchGroup(own->m_pOwnerRacer, own->m_launchGroup, group, kMaxGroup, count);
	for (int i = 0; i < count; ++i)
	{
		WeaponObject* const weapon = group[i];
		if (weapon == m_pWeapon)
		{
			continue;
		}
		Racer** const list = weapon->m_targetting.m_pIgnored;
		if (remove == 0)
		{
			weapon->m_targetting.AddIgnoreRacer(racer);
		}
		else
		{
			for (int j = 0; j < kMaxIgnore; ++j)
			{
				if (list[j] == racer)
				{
					list[j] = 0;
					break;
				}
			}
		}
	}
}

void WeaponTargetAquisition::SetIgnoreRacers(WeaponLaunchProperties* props)
{
	if (props == 0)
	{
		return;
	}
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if ((props->m_ignoreMask & (1u << i)) == 0 || RaceHandler::m_ppCar == 0 || i < 0 ||
			i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		if (i == props->m_targetIndex)
		{
			props->m_targetIndex = -1;
		}
		AddIgnoreRacer(racer);
	}
}

// A new target acquisition has no owner weapon and starts in mode 1 without a weapon.
WeaponTargetAquisition::WeaponTargetAquisition()
{
	m_pWeapon = 0;
	Initialise(0, 1);
}

void WeaponTargetAquisition::EvadeCurrentTarget(unsigned int a, unsigned int b)
{
	const int count = m_numEvaded;
	for (int i = 0; i < count; ++i)
	{
		if (m_pEvaded[i] == m_pTarget)
		{
			return;
		}
	}

	Racer* const target = m_pTarget;
	if (m_evadedTarget == 0 && target != 0 && target->IsLocallyControlled())
	{
		if (count < kMaxIgnore)
		{
			m_pEvaded[count] = target;
			m_numEvaded = m_numEvaded + 1;
		}
		m_evadedTarget = 1;
		RaceHandler::m_pWorld->m_pWeaponManager->SendNetMessage_EvadeWeapon(m_pTarget, m_pWeapon, a, b);
		AddIgnoreRacer(m_pTarget);
		m_targetPending = 1;
		m_pPendingTarget = 0;
	}
}

// GetHomingTargetCar: of the race's racers (the game config's count) other than the weapon's owner, not out of the race (flags
// 0x6000000), not blocked for lock-on, allowed by the weapon and not ignored, the nearest whose distance ahead is positive and
// within the lock range (above the minimum, below the maximum); none without a weapon or owner.
Racer* WeaponTargetAquisition::GetHomingTargetCar()
{
	if (m_pWeapon == 0 || m_pWeapon->m_pOwnerRacer == 0)
	{
		return 0;
	}
	SlSimdMath::SlVector4 nearest = SlSimdMath::SlVec(_mm_set_ss(3.4028235e+37f));       // the distance in the x lane
	Racer* target = 0;
	for (int i = 0; i < g_GameConfig.m_numCars; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer == m_pWeapon->m_pOwnerRacer || (racer->m_statusController.m_activeStatusMask & 0x6000000) != 0)
		{
			continue;
		}
		unsigned int reason = 0;
		if (IsBlockedForLockOn(racer, reason) || m_pWeapon->AllowLockOn(racer) == 0 || ShouldIgnoreRacer(racer) != 0)
		{
			continue;
		}
		using namespace SlSimdMath;
		const float length = CalcDistanceToTarget(racer);
		const SlVec distance = _mm_load_ss(&length);
		const SlVec all = SplatX(distance);
		if (AllLess(SlVec::Zero(), all) && AllLess(all, SplatX(SlVec(nearest))) &&
			AllLess(SlVec::Splat(m_minLockDistance), all) && AllLess(all, SlVec::Splat(m_maxLockDistance)))
		{
			target = racer;
			nearest = distance;
		}
	}
	return target;
}

void WeaponTargetAquisition::OnChangeTarget(Racer* racer)
{
	if (m_pTarget != 0)
	{
		ChangeLaunchGroupTargetting(m_pTarget, 1);
	}
	m_pTarget = racer;
	if (racer != 0)
	{
		ChangeLaunchGroupTargetting(racer, 0);
	}

	if (m_pWeapon != 0 && m_pTarget != 0 && m_distanceMode == 1)
	{
		m_pWeapon->InitRacingLine(m_pTarget);
	}
}

void WeaponTargetAquisition::CheckAndNotifyTargetChange()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0 || weapon->m_pOwnerRacer == 0)
	{
		return;
	}

	WeaponManager* const manager = RaceHandler::m_pWorld->m_pWeaponManager;
	Racer* candidate = 0;
	if (m_targetPending == 0)
	{
		if (m_searchTime >= 0.0f)
		{
			candidate = GetHomingTargetCar();
		}
	}
	else
	{
		candidate = m_pPendingTarget;
		m_pPendingTarget = 0;
		m_targetPending = 0;
	}

	if (candidate != m_pTarget)
	{
		if (m_pWeapon->m_pOwnerRacer->IsLocallyControlled())
		{
			m_evadedTarget = 0;
			manager->SendNetMessage_WeaponChangeTarget(m_pWeapon, candidate);
		}
	}
}

void WeaponTargetAquisition::SearchForTarget()
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon != 0)
	{
		const float elapsed = weapon->m_lifetime - weapon->m_age;
		if (m_searchTime < 0.0f || elapsed < m_searchTime)
		{
			CheckAndNotifyTargetChange();
		}
	}
}

void WeaponTargetAquisition::UpdateTargetValidity()
{
	if (m_pTarget == 0)
	{
		return;
	}

	if (m_dropWhenPassed != 0)
	{
		if (CalcDistanceToTarget(m_pTarget) < 0.0f)
		{
			CheckAndNotifyTargetChange();
			return;
		}
	}

	if (GetIsInBlockingDistance() != 0)
	{
		unsigned int reason = 0;
		if (IsBlockedForLockOn(m_pTarget, reason))
		{
			if (ShouldIgnoreRacer(m_pTarget) == 0)
			{
				EvadeCurrentTarget(reason, 1);
			}
		}
	}

	if (m_targetPending == 1)
	{
		CheckAndNotifyTargetChange();
	}
}

void WeaponTargetAquisition::Update(float deltaTime)
{
	m_updateTimer = m_updateTimer - deltaTime;
	if (m_updateTimer <= 0.0f)
	{
		m_updateTimer = m_updateInterval;
		if (m_pWeapon == 0)
		{
			return;
		}

		if (m_forwardTargeting == 0)
		{
			if (m_pTarget == 0)
			{
				CheckAndNotifyTargetChange();
			}
		}
		else
		{
			if (m_pTarget == 0)
			{
				SearchForTarget();
				return;
			}
			UpdateTargetValidity();
		}
	}
}
