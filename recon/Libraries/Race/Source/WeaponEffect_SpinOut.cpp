// The functions of WeaponEffect_SpinOut whose bodies are listed under other files.
// Identifiers that are not from the matched symbols are descriptive guesses: m_effectWasEnabled, the k* constants,
// BaseByte, the parameter names, and the meanings given to the WeaponEffect_Base fields.
#include "Libraries/Race/Source/Racer.h"
#include "WeaponEffect_SpinOut.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Hash handed to the WeaponEffect_Base constructor; which string it is the hash of is not known.
	// WeaponEffect_Stun passes the same value.

	// Value InitialiseService stores in WeaponEffect_Base::m_statusMask (this effect's status bit, as in
	// the sibling WeaponEffect_* classes).

	// Argument of Racer::RemoveAttachedWeapons; its meaning is not known from this file.
	const unsigned int kRemoveAttachedWeapons_Arg = 0;
}

void WeaponEffect_SpinOut::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_SpinOut;
}

void WeaponEffect_SpinOut::EffectEnabled()
{
	WeaponEffect_Base::EffectEnabled();

	m_pRacer->RemoveAttachedWeapons(kRemoveAttachedWeapons_Arg);
}

WeaponEffect_SpinOut::WeaponEffect_SpinOut()
	: WeaponEffect_Base(GameEffectHash_None)
{
	Reset();
}

WeaponEffect_SpinOut::~WeaponEffect_SpinOut()
{
}

// The class overrides UpdateService; the override only forwards to the base.
void WeaponEffect_SpinOut::UpdateService(float dt)
{
	WeaponEffect_Base::UpdateService(dt);
}

void WeaponEffect_SpinOut::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}

void WeaponEffect_SpinOut::UpdateEffect(float dt)
{
	WeaponEffect_Base::UpdateEffect(dt);

	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}

// The function, which WeaponEffect_Base does not have: the acceleration, 0 while the effect is enabled.
float WeaponEffect_SpinOut::FilterAccn(float value)
{
	if (m_effectEnabled != 0)
	{
		return 0.0f;
	}
	return value;
}
