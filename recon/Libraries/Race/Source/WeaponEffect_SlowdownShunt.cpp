#include "Libraries/Race/Source/Racer.h"
#include "WeaponEffect_SlowdownShunt.h"
#include "WeaponEffect_SpinOut.h"
#include "WeaponEffect_UFO.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void WeaponEffect_SlowdownShunt::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_SlowdownShunt;
}

WeaponEffect_SlowdownShunt::WeaponEffect_SlowdownShunt()
	: WeaponEffect_Base(GameEffectHash_None)
{
	WeaponEffect_SlowdownShunt::Reset();
	m_effectWasEnabled = false;
}

WeaponEffect_SlowdownShunt::~WeaponEffect_SlowdownShunt()
{
}

// The update is shared with other effects (a base update, then the flag is set when the effect has been enabled). It is
// the same body as WeaponEffect_UFO::UpdateEffect.
void WeaponEffect_SlowdownShunt::UpdateEffect(float deltaTime)
{
	WeaponEffect_Base::UpdateEffect(deltaTime);
	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}

// 0x008B64B0 folded on PC with WeaponEffect_Explosion::UpdateService
void WeaponEffect_SlowdownShunt::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}

// 0x008B6470 folded into WeaponEffect_SpinOut::Reset on PC (identical code)
void WeaponEffect_SlowdownShunt::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}
