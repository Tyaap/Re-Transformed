// CheckForLaunch is shared with WeaponLauncher_Rocket / WeaponLauncher_Mine and is not defined here.
// Identifiers that are not from the matched symbols are descriptive guesses: m_allStarEffects,
// WeaponLauncherAllStarEffects::OnCreate, WeaponSetupManager::GetBlastSetup, RaceHandler::m_pWorld (spelling only), the
// k* constants, SetupFloat and all locals and parameter names.
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"

#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"
#include "WeaponLauncher_AllStarBlast.h"

#include "Libraries/Race/Source/RacingGame/WeaponLauncher_Mine.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"
#include "WeaponSetupManager.h"
#include "WeaponSetup_Blast.h"
#include "WeaponSetup_Mine.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x006FA880
WeaponLauncher_Blast::WeaponLauncher_Blast()
{
	m_weaponType = kWPN_BLAST;
}

void WeaponLauncher_AllStarBlast::OnCreate()
{
	WeaponLauncherBase::OnCreate();
	m_allStarEffects.OnCreate();
}

void WeaponLauncher_AllStarBlast::OnAllocate()
{
	m_allStarEffects.m_pRacer = m_pOwner;
	m_allStarEffects.OnAllocate();
}

void WeaponLauncher_AllStarBlast::OnLaunch(unsigned int shot)
{
	const WeaponSurfaceTypes surfaceType = WeaponHelpers::GetSurfaceTypeFromDriveMode(m_pOwner);
	Racer* const owner = m_pOwner;
	const unsigned int weaponType = GetWeaponType(shot);

	const WeaponSetup_Blast* setup = WeaponHelpers::GetWeaponSetupManager()->GetBlastSetup(static_cast<WeaponType>(weaponType), surfaceType, owner);

	m_recoilTime = setup->m_reloadTime;

	WeaponLauncherBase::OnLaunch(shot);
}

void WeaponLauncher_AllStarBlast::Update(float dt)
{
	m_allStarEffects.Update(dt);
	WeaponLauncherBase::Update(dt);
}

int WeaponLauncher_AllStarBlast::IsAbleToReload() const
{
	return m_allStarEffects.IsAbleToReload(static_cast<WeaponType>(m_weaponType));
}

void WeaponLauncher_AllStarBlast::OnReload()
{
	m_allStarEffects.OnReload();
}

int WeaponLauncher_AllStarBlast::ReadyToDestroy()
{
	// kill the blast this racer still has active, if any
	WeaponManager* const weaponManager =
		RaceHandler::m_pWorld->m_pWeaponManager;
	WeaponObject* const activeWeapon =
		weaponManager->GetActiveWeapon(m_weaponType, m_pOwner);
	if (activeWeapon != 0)
	{
		activeWeapon->SetKill(0);
	}

	return m_allStarEffects.ReadyToDestroy();
}

int WeaponLauncher_AllStarBlast::OnLaunchRequested()
{
	m_allStarEffects.OnLaunchRequested();
	return 1;
}

int WeaponLauncher_AllStarBlast::OnUpdatePendingLaunch()
{
	return m_allStarEffects.OnUpdatePendingLaunch();
}

void WeaponLauncher_AllStarBlast::OnDestroy(unsigned int reason)
{
	m_allStarEffects.OnDestroy(reason);
}

WeaponLauncher_AllStarBlast::WeaponLauncher_AllStarBlast()
{
	m_weaponType = kWPN_BLAST_ALLSTAR;
}

WeaponLauncher_AllStarBlast::~WeaponLauncher_AllStarBlast()
{
}

// 0x00815CD0 folded into WeaponLauncher_Mine::CheckForLaunch on PC (identical code)
void WeaponLauncher_AllStarBlast::CheckForLaunch(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
	if (!IsRecoiling())
	{
		WeaponLauncherBase::CheckForLaunch(a, b, c, d);
	}
}
