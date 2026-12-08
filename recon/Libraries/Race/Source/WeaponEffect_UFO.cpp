// WeaponEffect_UFO's functions, with the base class's Reset.
#include "SlMemory/Common/SlMemory.h"
#include "WeaponEffect_UFO.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

// the base reset: the effect's flags and state cleared, its direction zeroed
void WeaponEffect_Base::Reset()
{
	m_effectEnabled = 0;
	m_hitPending = 0;
	m_playHitAnim = 0;
	m_direction = g_SlVector4_Zero;
	m_hitInfoA = 0;
	m_level = 0;
	m_originator = SlowdownOriginator_None;
}

void WeaponEffect_UFO::Reset()
{
	WeaponEffect_Base::Reset();
	m_effectWasEnabled = false;
}

// The class overrides UpdateService; the override only forwards to the base.
void WeaponEffect_UFO::UpdateService(float dt)
{
	WeaponEffect_Base::UpdateService(dt);
}

void WeaponEffect_UFO::UpdateEffect(float dt)
{
	WeaponEffect_Base::UpdateEffect(dt);

	if (m_effectEnabled != 0)
	{
		m_effectWasEnabled = true;
	}
}

void WeaponEffect_UFO::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = status_UFO;
}

// a forward to the base implementation
void WeaponEffect_UFO::EffectEnabled()
{
	WeaponEffect_Base::EffectEnabled();
}

WeaponEffect_UFO::WeaponEffect_UFO()
	: WeaponEffect_Base(GameEffectHash_UFOCar_Status)
{
	Reset();
}

// 0x008B7990
WeaponEffect_UFO::~WeaponEffect_UFO()
{
}
