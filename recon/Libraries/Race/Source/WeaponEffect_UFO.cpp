// The functions of WeaponEffect_UFO whose bodies are listed under other files.
// Identifiers that are not from the matched symbols are descriptive guesses: m_effectWasEnabled, the k* constants,
// BaseByte, BaseVector, and the meanings given to the WeaponEffect_Base fields.
#include "SlMemory/Common/SlMemory.h"
#include "WeaponEffect_UFO.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

// It is listed under WeaponEffect_UFO, but it is the WeaponEffect_Base entry, and the UFO constructor and the UFO override
// both call it as the base version. The 16 bytes are loaded from an all-zero constant.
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
	m_statusMask = ::status_UFO;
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

// 0x008B7990 is the compiler-generated deleting destructor: it sets this class's vtable, calls the
// WeaponEffect_Base destructor and, if bit 0 of its argument is set, frees the object
// through the global allocator. Nothing in it comes from a hand-written body.
WeaponEffect_UFO::~WeaponEffect_UFO()
{
}
