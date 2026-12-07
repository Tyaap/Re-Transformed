#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "WeaponEffectSetup.h"
#include "WeaponEffect_HomingMissile.h"
#include "World.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Value this class returns. The base implementation only ever returns 0, 1, 2, 4 or 8.
	const int kHitDirection_HomingMissile = 0x10;
}

void WeaponEffect_HomingMissile::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_HomingMissile;
}

// The class overrides UpdateService; the override only forwards to the base.
void WeaponEffect_HomingMissile::UpdateService(float dt)
{
	WeaponEffect_Base::UpdateService(dt);
}

int WeaponEffect_HomingMissile::GetCollisionDir(const SlSimdMath::SlVector4&)
{
	return kHitDirection_HomingMissile;
}

void WeaponEffect_HomingMissile::EffectEnabled()
{
	if (m_pRacer != 0)
	{
		WeaponEffect_Base::EffectEnabled();

		Racer* const racer = m_pRacer;
		if (racer->m_driveMode == ::eDriveMode_Boat)
		{
			RaceHandler::m_pWorld->m_pEffectsManager
				->TriggerScreenSplash(racer, false, true);
		}

		TriggerLocalHitEffect(GameEffectHash_LOCAL_HIT_01, GameEffectHash_LOCAL_HIT_01_FlySmall);
	}
}

void WeaponEffect_HomingMissile::InitialiseSetupParams(WeaponEffectSetup* setup)
{
	// m_pSetup is this effect's entry of the setup; only set once
	if (m_pSetup == 0)
	{
		m_pSetup = &setup->m_effects[1];
	}
}
