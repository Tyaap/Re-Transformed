
#include "SlMemory/Common/SlMemory.h"
#include "CarGearbox.h"

#include <math.h>
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

namespace
{
	const int kGear_Neutral = -1;
}

// the setup pointer cleared (the PC build folds the deleting destructor with ~CarEngine)
CarGearbox::~CarGearbox()
{
	m_pSetup = 0;
}

void CarGearbox::SetGear(int gear)
{
	m_gear = gear;
	if (gear == kGear_Neutral)
	{
		m_ratio = 1.0f;
		m_inertia = 1e-06f;
		m_inverseInertia = 1e+06f;
		return;
	}
	const CarDrivelineSetup* const setup = m_pSetup;
	m_ratio = setup->m_mFGearRatios[gear] * m_finalRatios[gear];
	const float inertia = setup->m_mFGearInertias[gear];
	m_inertia = inertia;
	m_inverseInertia = inertia != 0.0f ? 1.0f / inertia : 1.0f;
}

unsigned int CarGearbox::GetBestGear(float speed) const
{
	if (speed < 0.0f)
	{
		return 0;
	}
	const unsigned int gears = m_pSetup->m_mUNumGears;
	for (unsigned int gear = 0; gear < gears; ++gear)
	{
		const unsigned int next = gear + 1;
		const float topSpeed = next == 0xFFFFFFFF ? kUnlimited : m_topRotations[next] / m_finalRatios[next];
		if (speed < topSpeed)
		{
			return next;
		}
	}
	return gears;
}

// a new gear while the clutch is not already working: the clutch takes twice the given time, and
// the gear waits for it (or is taken at once without a clutch time)
void CarGearbox::ChangeGearToAutoClutch(int gear, float time)
{
	if (gear != m_gear && m_clutchTimer == 0.0f)
	{
		m_clutchTime = time;
		const float timer = time * 2.0f;
		m_clutchTimer = timer;
		if (timer <= 0.0f)
		{
			SetGear(gear);
			m_clutchTimer = 0.0f;
		}
		else
		{
			m_pendingGear = gear;
		}
	}
}

// every part of the drive line reset, all final ratios 1:1, first gear (inline), the clutch idle
// What each gear's ratio makes of the engine's speeds: the rotations below which a change down
// follows goes by the ratio of the gear beneath (none for reverse and first), the top rotations by
// its own. The ratios are per radian a second and the speeds per minute.
void CarGearbox::UpdateSetup(float topRpm)
{
	const double kRpmPerRadianD = static_cast<double>(9.549296f);
	const float zero = 0.0f;
	for (unsigned int i = 0; i < 8; ++i)
	{
		if (i > 1)
		{
			const float below = static_cast<float>(m_pSetup->m_mFGearRatios[i - 1] * kRpmPerRadianD);
			m_shiftDownRotations[i] = below != zero ? m_pSetup->m_mFShiftDownRPM / below : zero;
		}
		else
		{
			m_shiftDownRotations[i] = zero;
		}
		const float ratio = static_cast<float>(m_pSetup->m_mFGearRatios[i] * kRpmPerRadianD);
		m_topRotations[i] = ratio != zero ? topRpm / ratio : zero;
	}
}

void CarGearbox::Reset()
{
	m_maxRotations = kUnlimited;
	m_minRotations = -kUnlimited;
	m_acceleration = 0.0f;
	m_velocity = 0.0f;
	for (int i = 0; i < 8; ++i)
	{
		m_finalRatios[i] = 1.0f;
	}
	m_gear = 1;
	const CarDrivelineSetup* const setup = m_pSetup;
	m_ratio = setup->m_mFGearRatios[1] * m_finalRatios[1];
	const float inertia = setup->m_mFGearInertias[1];
	m_inertia = inertia;
	m_inverseInertia = inertia != 0.0f ? 1.0f / inertia : 1.0f;
	m_pendingGear = 0;
	m_clutchTimer = 0.0f;
	m_reverseRequested = 0;
	m_clutchAmount = 0.0f;
	m_clutchTime = 0.0f;
}

// the top gear's top speed (unlimited without gears)
float CarGearbox::GetMaxSpeed() const
{
	const int gears = static_cast<int>(m_pSetup->m_mUNumGears);
	float speed;
	if (gears == -1)
	{
		speed = kUnlimited;
	}
	else
	{
		speed = m_topRotations[gears] / m_finalRatios[gears];
	}
	return speed;
}

// the step of every part, then the clutch: its timer runs down, the clutch opens over the first
// half and closes over the second (the amount 0..1); the waiting gear is taken at the middle, and
// the timer stops at 0
void CarGearbox::Integrate(float dt)
{
	CarDriveLineComponent::Integrate(dt);
	if (m_clutchTimer != 0.0f)
	{
		const float previous = m_clutchTimer;
		m_clutchTimer = m_clutchTimer - dt;
		if (m_clutchTime < m_clutchTimer)
		{
			const float over = (m_clutchTimer - m_clutchTime) / m_clutchTime;
			m_clutchAmount = 1.0f - over;
		}
		else
		{
			m_clutchAmount = m_clutchTimer / m_clutchTime;
		}
		float amount;
		if (m_clutchAmount < 0.0f)
		{
			amount = 0.0f;
		}
		else if (m_clutchAmount > 1.0f)
		{
			amount = 1.0f;
		}
		else
		{
			amount = m_clutchAmount;
		}
		m_clutchAmount = amount;
		if (m_clutchTime < previous && m_clutchTime >= m_clutchTimer)
		{
			SetGear(m_pendingGear);
		}
		if (m_clutchTimer <= 0.0f)
		{
			m_clutchTimer = 0.0f;
			m_pendingGear = 0;
		}
	}
}

// the automatic gears while the clutch is idle: into reverse (when asked) or out of it when nearly
// still (below 10 and the demand not above 10 / not below -10); else up a gear above the shift-up
// rotations when the speed is near the target (over 0.9 of it), or down to the lowest gear whose
// shift-down speed (scaled by 1/scale) is not above the speed
void CarGearbox::CalcAutomaticGears(float speed, float target, float scale)
{
	if (m_clutchTimer != 0.0f)
	{
		return;
	}
	if (m_reverseRequested != 0 && m_gear != 0 && fabsf(speed) < 10.0f && target <= 10.0f)
	{
		ChangeGearToAutoClutch(0, m_pSetup->m_mFReverseClutchTimer);
		return;
	}
	if (m_reverseRequested == 0 && m_gear == 0 && fabsf(speed) < 10.0f && target >= -10.0f)
	{
		ChangeGearToAutoClutch(1, m_pSetup->m_mFReverseClutchTimer);
		return;
	}
	const int gear = m_gear;
	if (gear == 0 || gear == kGear_Neutral)
	{
		return;
	}
	const CarDrivelineSetup* const setup = m_pSetup;
	const float rpm = static_cast<float>(m_velocity * static_cast<double>(9.549296f)) * m_ratio;
	if (setup->m_mFShiftUpRPM < rpm)
	{
		if (target > static_cast<double>(0.1f))
		{
			const float ratio = speed / target;
			if (ratio > static_cast<double>(0.9f))
			{
				ChangeGearAutoClutch(1);
			}
		}
		return;
	}
	if (gear <= 1)
	{
		return;
	}
	float inverseScale = 1.0f;
	if (scale != 0.0f)
	{
		inverseScale = 1.0f / scale;
	}
	int lower = gear;
	while (m_shiftDownRotations[lower] * inverseScale / m_finalRatios[lower] > speed && lower > 1)
	{
		--lower;
	}
	if (lower != gear)
	{
		ChangeGearToAutoClutch(lower, setup->m_mFClutchTimer);
	}
}

// the gear changed by a step (kept between neutral and the top gear) with the clutch
void CarGearbox::ChangeGearAutoClutch(int change)
{
	int gear = m_gear + change;
	if (gear < kGear_Neutral)
	{
		gear = kGear_Neutral;
	}
	else if (gear > static_cast<int>(m_pSetup->m_mUNumGears))
	{
		gear = static_cast<int>(m_pSetup->m_mUNumGears);
	}
	ChangeGearToAutoClutch(gear, m_pSetup->m_mFClutchTimer);
}
