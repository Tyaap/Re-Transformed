// The functions of WeaponEffect_Stun whose bodies are listed under other files.
// Identifiers that are not from the matched symbols are descriptive guesses: m_effectWasEnabled, the k* constants,
// BaseByte, SetupFloat, the parameter names, and the meanings given to the WeaponEffect_Base fields.
#include "SlMemory/Common/SlMemory.h"
#include "WeaponEffect_Stun.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Hash handed to the WeaponEffect_Base constructor; which string it is the hash of is not known.
	// WeaponEffect_SpinOut passes the same value.

	// Value InitialiseService stores in WeaponEffect_Base::m_statusMask (this effect's status bit, as in
	// the sibling WeaponEffect_* classes).

	// Byte of WeaponEffect_Base that is padding in its generated header; set/cleared by
	// WeaponEffect_Base::CheckForEnable (a field of another class, read raw per the guide).

	// Subtracted (as a double) from that float for the last argument of StartParticleSystem.
	const double kParticleOffset = 0.75;
}

// 0x008B6410. Unlike WeaponEffect_SpinOut, this constructor does not call WeaponEffect_Base::Reset;
// it only clears the flag.
WeaponEffect_Stun::WeaponEffect_Stun()
	: WeaponEffect_Base(GameEffectHash_None)
{
	m_effectWasEnabled = false;
}

WeaponEffect_Stun::~WeaponEffect_Stun()
{
}

void WeaponEffect_Stun::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}

void WeaponEffect_Stun::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_Stun;
}

// The class overrides UpdateService; the override only forwards to the base.
void WeaponEffect_Stun::UpdateService(float dt)
{
	WeaponEffect_Base::UpdateService(dt);
}

// GetVehicleSetup is called three times: once for the null test and once per float argument
// (the one for the last argument first).
void WeaponEffect_Stun::EffectEnabled()
{
	WeaponEffect_Base::EffectEnabled();

	if (GetVehicleSetup() != 0)
	{
		StartParticleSystem(const_cast<char*>("EmDefVParticleSystem_AMY_HIT"),
			GetVehicleSetup()->m_totalDuration,
			static_cast<float>(GetVehicleSetup()->m_totalDuration - kParticleOffset));
	}
}

void WeaponEffect_Stun::UpdateEffect(float dt)
{
	WeaponEffect_Base::UpdateEffect(dt);

	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}

// The function, which WeaponEffect_Base does not have: the acceleration, 0 while the effect is enabled.
float WeaponEffect_Stun::FilterAccn(float value)
{
	if (m_effectEnabled != 0)
	{
		return 0.0f;
	}
	return value;
}
