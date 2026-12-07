// Identifiers that are not from the matched symbols are
// descriptive guesses: SetEffectSetup, the k* constants, BaseByte, and the meanings given to the
// WeaponEffect_Base fields.
#include "SlMemory/Common/SlMemory.h"
#include "WeaponEffectSetup.h"
#include "WeaponEffect_1stPlaceAttack.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void WeaponEffect_1stPlaceAttack::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_1stPlaceAttack;
}

void WeaponEffect_1stPlaceAttack::UpdateService(float dt)
{
	WeaponEffect_Base::UpdateService(dt);

	if (m_effectEnabled != 0)
	{
		m_playHitAnim = 1;
	}
}

void WeaponEffect_1stPlaceAttack::InitialiseSetupParams(WeaponEffectSetup* setup)
{
	// m_pSetup is this effect's entry of the setup; only set once
	if (m_pSetup == 0)
	{
		m_pSetup = &setup->m_effects[9];
	}
}
