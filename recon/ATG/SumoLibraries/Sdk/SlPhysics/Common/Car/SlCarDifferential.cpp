
// An axle's differential between its two wheels: the drive torque and inertia go to
// both wheels; while the wheels slip in opposite directions for more than ten steps, or always with
// a locking coefficient and some torque, the wheels are made to turn at their mean speed.
#include "SlMemory/Common/SlMemory.h"
#include "CarDifferential.h"
#include "SlCarSetup.h"
#include "SlCarWheel.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"
#include "SeCore/Common/SeTickRate.h"

CarDifferential::~CarDifferential()
{
	m_pWheelA = 0;
	m_pWheelB = 0;
}

void CarDifferential::Reset()
{
	m_unlockedSteps = 0;
	CarDriveLineComponent::Reset();
	m_torque = 0.0f;
}

// the drive line's inertia seen by the wheel and the share of it in the stability limit, each
// kept within 0 and unlimited
void CarWheel::SetDriveInertia(float inertia, float peakMix)
{
	inertia = inertia < 0.0f ? 0.0f : (inertia > kUnlimited ? kUnlimited : inertia);
	m_driveInertia = inertia;
	peakMix = peakMix < 0.0f ? 0.0f : (peakMix > kUnlimited ? kUnlimited : peakMix);
	m_peakInertiaMix = peakMix;
	UpdateEffectiveInertia();
}

void CarDifferential::ApplyDifferential()
{
	CarWheel* const wheelA = m_pWheelA;
	const float slipProduct = wheelA->m_slipRatio * m_pWheelB->m_slipRatio;
	if (slipProduct <= 0.0f)
	{
		++m_unlockedSteps;
	}
	else
	{
		m_unlockedSteps = 0;
	}
	// (10 steps of a 60 Hz tick: as many fast ticks as fill the same time)
	if (m_unlockedSteps <= SeTickRate::Ticks(10, SeTickRate::N()) && !((&m_pSetup->m_mFDiffLockingCoeffFront)[m_index] > 0.0f && m_torque > 0.0f))
	{
		return;
	}
	const float mean = (wheelA->m_velocity + m_pWheelB->m_velocity) * 0.5f;
	wheelA->m_velocity = mean;
	wheelA->m_velocity = wheelA->ClampRotations(mean);
	CarWheel* const wheelB = m_pWheelB;
	wheelB->m_velocity = mean;
	wheelB->m_velocity = wheelB->ClampRotations(mean);
	m_unlockedSteps = 0;
}

void CarDifferential::LockVelocityToWheels()
{
	const float mean = (m_pWheelB->m_velocity + m_pWheelA->m_velocity) * 0.5f;
	m_velocity = ClampRotations(mean);
}

// the wheels' rotation limits
void CarDifferential::UpdateMaxRotations(float maxRotations)
{
	m_pWheelA->m_maxRotations = maxRotations;
	m_pWheelB->m_maxRotations = maxRotations;
}

void CarDifferential::UpdateMinRotations(float minRotations)
{
	m_pWheelA->m_minRotations = minRotations;
	m_pWheelB->m_minRotations = minRotations;
}
