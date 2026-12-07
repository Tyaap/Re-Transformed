// Identifiers that are not from the matched symbols are
// descriptive guesses: m_fireTimer, m_wantsLaunch, kWPN_AIR_MACHINEGUN,
// and the parameter names.
#include "WeaponLauncher_MachineGun.h"
#include "WeaponObject_MachineGunParams.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_MachineGun.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Hands out the "fire now" flag once and clears it.
int WeaponLauncher_MachineGun::OnDerivedWantsLaunch()
{
	const int wantsLaunch = m_wantsLaunch;
	m_wantsLaunch = 0;
	return wantsLaunch;
}

// While WeaponLauncherBase::m_fireHeld is
// zero the timer is held at the fire interval; otherwise the timer runs down and each time it
// expires one launch is requested. The base class's Update is not called.
void WeaponLauncher_MachineGun::Update(float dt)
{
	if (m_fireHeld != 0)
	{
		m_fireTimer -= dt;
		if (m_fireTimer <= 0.0f)
		{
			m_wantsLaunch = 1;
			m_fireTimer = g_WeaponObject_MachineGun_params.m_fFireRate;
		}
	}
	else
	{
		m_wantsLaunch = 0;
		m_fireTimer = g_WeaponObject_MachineGun_params.m_fFireRate;
	}
}

WeaponLauncher_MachineGun::WeaponLauncher_MachineGun()
{
	m_fireTimer = 0.0f;
	m_wantsLaunch = 0;
	m_weaponType = kWPN_AIR_MACHINEGUN;
}

void WeaponLauncher_MachineGun::OnUpdateInventory(int)
{
}

// the machine gun never needs its fire button released between shots
int WeaponLauncher_MachineGun::OnWeaponNeedsDebounce()
{
	return 0;
}
