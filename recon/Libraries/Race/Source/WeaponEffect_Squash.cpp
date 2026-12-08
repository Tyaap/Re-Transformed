#include "Racer.h"
#include "WeaponEffect_SlowdownShunt.h"
#include "WeaponEffect_SpinOut.h"
#include "WeaponEffect_Squash.h"
#include "WeaponEffect_UFO.h"
#include "VehicleAudioTweaks.h"

void WeaponEffect_Squash::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = status_Squash;
}

WeaponEffect_Squash::WeaponEffect_Squash()
	: WeaponEffect_Base(GameEffectHash_None)
{
	WeaponEffect_Squash::Reset();
	m_effectWasEnabled = false;
}

WeaponEffect_Squash::~WeaponEffect_Squash()
{
}

void WeaponEffect_Squash::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}

void WeaponEffect_Squash::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}

void WeaponEffect_Squash::UpdateEffect(float deltaTime)
{
	WeaponEffect_Base::UpdateEffect(deltaTime);
	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}
