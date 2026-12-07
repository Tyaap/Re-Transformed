// The call the pseudo-C shows as DriftBoostService::Reset is really a Racer
// member that forwards to BoostService::RequestBoost; it is renamed Racer::RequestBoost in
// this workspace's manual request file.
//
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_pWeaponObject, m_boostsRemaining, m_timer, m_isBoosting, m_pSetup,
// g_pBoostSystemSetup, the k* constants, the helpers in the anonymous namespace and all locals.
#include "Libraries/Race/Source/BoostSetup.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObject_Boost.h"
#include "WeaponSetupManager.h"
#include "Libraries/Race/Source/BoostService.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x00BD036C: the BoostSystemSetup that GameDatabase allocates (0x294 bytes) and frees

namespace
{
	const float kDefaultBoostTime = 1.5f;
	const float kWeaponLifeTime = 9999.0f;
}

WeaponObject_Boost::WeaponObject_Boost()
	: m_unknown0(0.0f),
	m_pWeaponObject(0),
	m_boostsRemaining(1)
{
}

void WeaponObject_Boost::StartBoost()
{
	BoostSystemSetup* const boostSetup = g_pBoostSystemSetup;
	const unsigned int level = boostSetup->m_pickUp.m_boostLevel;     // 1-based
	const BoostLevelSetup* const levelData = level > boostSetup->m_numLevels || level == 0 ? 0 : &boostSetup->m_levels[level - 1];

	m_timer = levelData != 0 ? levelData->m_duration : kDefaultBoostTime;

	m_pWeaponObject->m_pOwnerRacer->m_statusController.SetStatus(::status_WeaponBoost, kStatusForever);
	m_pWeaponObject->m_pOwnerRacer->RequestBoost(BoostType_PickUp, 0xFFFFFFFF, -1.0f, 1, 1.0f);

	--m_boostsRemaining;
	m_isBoosting = 1;
}

void WeaponObject_Boost::StopBoost()
{
	if (m_pWeaponObject != 0 && m_pWeaponObject->m_pOwnerRacer != 0)
	{
		m_pWeaponObject->m_pOwnerRacer->m_statusController.ClearStatus(::status_WeaponBoost);

		m_pWeaponObject->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);

		const int control = m_pWeaponObject->m_pOwnerRacer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			m_pWeaponObject->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
		}

		if (m_boostsRemaining > 0)
		{
			// wait for the delay at the start of the setup block, then boost again
			m_isBoosting = 0;
			m_timer = m_pSetup->m_multiShotDelay;
			return;
		}

		m_pWeaponObject->SetKill(0);
	}
	m_isBoosting = 0;
}

void WeaponObject_Boost::Init_Boost(int /*unused*/, int boostCount)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0 && weapon->m_pOwnerRacer != 0)
	{
		const WeaponSurfaceTypes surfaceType = weapon->m_surfaceType;
		m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetBoostSetup(surfaceType);

		m_pWeaponObject->m_age = kWeaponLifeTime;
		m_pWeaponObject->m_lifetime = m_pWeaponObject->m_age;
		m_boostsRemaining = boostCount;
		StartBoost();
	}
}

void WeaponObject_Boost::Update(float dt)
{
	m_timer -= dt;
	if (m_timer < 0.0f && m_pWeaponObject->m_age > 0.0f)
	{
		if (m_isBoosting != 0)
		{
			StopBoost();
		}
		else
		{
			StartBoost();
		}
	}
}

void WeaponObject_Boost::Destroy()
{
	if (m_isBoosting != 0)
	{
		m_boostsRemaining = 0;
		StopBoost();
	}
}
