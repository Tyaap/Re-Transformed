#include "Racer.h"
#include "WeaponEffect_SpinOut.h"
#include "VehicleAudioTweaks.h"

namespace
{
	// Argument passed to Racer::RemoveAttachedWeapons.
	const unsigned int kRemoveAttachedWeapons_Arg = 0;
}

void WeaponEffect_SpinOut::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = status_SpinOut;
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

// The acceleration passed on: 0 while the effect is enabled.
float WeaponEffect_SpinOut::FilterAccn(float value)
{
	if (m_effectEnabled != 0)
	{
		return 0.0f;
	}
	return value;
}
