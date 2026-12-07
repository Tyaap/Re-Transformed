// WeaponObjectAllStarEffects::~WeaponObjectAllStarEffects() has no address of its own. Its inline
// definition lives in recon/Libraries/Race/Source/WeaponObject_AllStarBlast.cpp and is NOT repeated
// here; this file needs it to be visible (ideally from a shared header).
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_allStarEffects, the k* constants, the helper functions in
// the anonymous namespace and all locals. The object size 0x690 is 0x360 + 0x330; the object
// is constructed in place inside WeaponObject.
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncher_Mine.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectAllStarEffects.h"
#include "WeaponObjectEffects.h"
#include "WeaponObject_AllStarMine.h"
#include "WeaponObject_Pursuit.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class GameEffectAnimation;

using SlSimdMath::SlVector4;

// 0x007DB060 folded into WeaponObject_Pursuit::EndEffect on PC (identical code): the all-star
// effects go when the effect animation ends
void WeaponObject_AllStarMine::EndEffect(GameEffectAnimation*, int)
{
	m_allStarEffects.Destroy();
}

void WeaponObject_AllStarMine::UpdateEffect(GameEffectAnimation* /*animation*/, WeaponObject* /*weapon*/)
{
	SlSimdMath::SlMatrix4 transform;
	WeaponObject_Mine::CalculateScaleTransform(transform, m_pWeapon);
	m_allStarEffects.Update(transform, 0.0f);
}

void WeaponObject_AllStarMine::AddEffects(const WeaponLaunchProperties& properties)
{
	WeaponObject* const weapon = m_pWeapon;
	if (weapon == 0 || weapon->m_pOwnerRacer == 0)
	{
		return;
	}

	Inventory* const inventory = static_cast<Inventory*>(
		weapon->m_pOwnerRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}

	WeaponLauncherBase* const launcher = inventory->GetCurrentWeaponLauncher();
	if (launcher == 0)
	{
		return;
	}

	// only while the racer's current launcher is still the one for this weapon
	const int weaponType = weapon->m_type;
	if (launcher->GetWeaponType(0) == static_cast<unsigned int>(weaponType))
	{
		m_allStarEffects.Create(*m_pWeapon,
			properties.m_vectorA,
			static_cast<WeaponLauncher_AllStarMine*>(launcher)->m_allStarEffects);
	}
}
