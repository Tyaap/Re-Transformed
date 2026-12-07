// Also defined here:
// WeaponObjectAllStarEffects::~WeaponObjectAllStarEffects()  -- implicit member-wise destructor
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_allStarEffects, g_SlVector4_Zero, the k* constants, the helper
// functions in the anonymous namespace and all locals.
#include "Libraries/Race/Source/RacingGame/GenericWeaponEffect.h"
#include "Inventory.h"
#include "Libraries/Race/Source/Racer.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponLauncher_AllStarBlast.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectAllStarEffects.h"
#include "WeaponObject_AllStarBlast.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

// 0x00AA26E0: sixteen zero bytes in .rdata, used as a zero vector in 25 places

void WeaponObject_AllStarBlast::EndExplosionEffects()
{
	m_allStarEffects.Destroy();
}

void WeaponObject_AllStarBlast::UpdateExplosionEffects(const SlSimdMath::SlMatrix4& /*matrix*/, float dt)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0 && weapon->m_pOwnerRacer != 0)
	{
		// the matrix argument is ignored; the effects follow the firing racer's body instead
		SlBody* const body = weapon->m_pOwnerRacer->GetPhysicsBody();
		m_allStarEffects.Update(body->m_shapeTransform, dt);
	}
}

void WeaponObject_AllStarBlast::CreateExplosionEffects()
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
		m_allStarEffects.Create(*m_pWeaponObject, g_SlVector4_Zero,
			static_cast<WeaponLauncher_AllStarBlast*>(launcher)->m_allStarEffects);
	}
}
