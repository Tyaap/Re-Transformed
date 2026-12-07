#include "Libraries/Race/Source/Racer.h"
#include "WeaponEffect_SlowdownShunt.h"
#include "WeaponEffect_SpinOut.h"
#include "WeaponEffect_Squash.h"
#include "WeaponEffect_UFO.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void WeaponEffect_Squash::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_Squash;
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

// 0x008B64B0 folded on PC with WeaponEffect_Explosion::UpdateService
void WeaponEffect_Squash::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}

// 0x008B6470 folded into WeaponEffect_SpinOut::Reset on PC (identical code)
void WeaponEffect_Squash::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}

// 0x008B6D90 folded into WeaponEffect_SlowdownShunt::UpdateEffect on PC (identical code)
void WeaponEffect_Squash::UpdateEffect(float deltaTime)
{
	WeaponEffect_Base::UpdateEffect(deltaTime);
	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}
