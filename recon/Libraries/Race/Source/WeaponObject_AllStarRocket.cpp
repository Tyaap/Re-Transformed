// WeaponObjectAllStarEffects::~WeaponObjectAllStarEffects() has no address of its own. Its inline
// definition lives in recon/Libraries/Race/Source/WeaponObject_AllStarBlast.cpp and is NOT repeated
// here; this file needs it to be visible (ideally from a shared header).
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_allStarEffects, the k* constants, the helper functions in the anonymous
// namespace and all locals.
#include "Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncher_Rocket.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectAllStarEffects.h"
#include "WeaponObject_AllStarRocket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

void WeaponObject_AllStarRocket::UpdateEffects(const SlSimdMath::SlMatrix4& matrix)
{
	m_allStarEffects.Update(matrix, 0.0f);
}

void WeaponObject_AllStarRocket::EndEffects()
{
	m_allStarEffects.Destroy();
}

void WeaponObject_AllStarRocket::CreateEffects(const WeaponLaunchProperties& properties)
{
	WeaponObject* const weapon = m_pWeaponObject;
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
		m_allStarEffects.Create(*m_pWeaponObject,
			properties.m_vectorA,
			static_cast<WeaponLauncher_AllStarRocket*>(launcher)->m_allStarEffects);
	}
}
