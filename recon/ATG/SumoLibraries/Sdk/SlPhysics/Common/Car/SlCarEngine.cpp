// The engine (GetMaxTorque / GetMinTorque): its torque at a speed lies between the braking torque
// (the setup's braking coefficient times the revs per second, scaled by the friction scale,
// negative) and the torque curve's value (scaled by the torque and boost scales, none while the
// torque is cut); the throttle, lifted by the idle throttle, picks between them. The rev limiter
// cuts the throttle for 0.07 s whenever the engine passes 98.5% of its top speed.
#include "SlMemory/Common/SlMemory.h"
#include "SlCarSetup.h"
#include "CarEngine.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeCore/Common/SeTickRate.h"

namespace
{
	const float kRpmToRadPerSec = 0.10471971f;
	const float kLimiterFraction = 0.985f;
}

CarEngine::~CarEngine()
{
	m_pSetup = 0;
}

void CarEngine::Reset()
{
	CarDriveLineComponent::Reset();
	m_noTorqueScale = 0;
	m_throttle = 0.0f;
	m_minTorque = 0.0f;
	m_maxTorque = 0.0f;
	m_torque = 0.0f;
	m_limiterTimer = 0.0f;
	m_torqueScale = 1.0f;
	m_boostTorqueScale = 1.0f;
	m_frictionScale = 1.0f;
	const CarDrivelineSetup* const setup = m_pSetup;
	const float lowest = setup->m_torqueCurve.m_fXMin;
	m_maxRotations = setup->m_torqueCurve.m_fXMax * kRpmToRadPerSec;
	m_minRotations = lowest * kRpmToRadPerSec;
	m_velocity = setup->m_mFEngineIdleRPM * kRpmToRadPerSec;
	m_velocity = ClampRotations(m_velocity);
}

// the braking torque at some revs (negative)
float CarEngine::GetMinTorque(float rpm) const
{
	return -(m_pSetup->m_mFEngineBrakingCoeff * m_frictionScale * (rpm * kPerMinute));
}

// the torque curve's torque at some revs, scaled (none while the torque is cut)
float CarEngine::GetMaxTorque(float rpm) const
{
	const float scale = m_noTorqueScale != 0 ? 0.0f : m_boostTorqueScale * m_torqueScale;
	return m_pSetup->m_torqueCurve.GetValue(rpm) * scale;
}

// The idle throttle: the part of the engine's torque at idle revs (the torque curve, none while
// the torque is cut) that is left over the friction torque at those revs.
void CarEngine::CalculateIdleThrottle()
{
	const float maximum = GetMaxTorque(m_pSetup->m_mFEngineIdleRPM);
	const float friction = GetMinTorque(m_pSetup->m_mFEngineIdleRPM);
	m_idleThrottle = 0.0f;
	if (maximum > friction)
	{
		m_idleThrottle = -friction / (maximum - friction);
	}
}

void CarEngine::CalcCurrentTorques(float dt)
{
	const float rpm = m_velocity * kRadPerSecToRpm;
	m_minTorque = GetMinTorque(rpm);
	m_maxTorque = GetMaxTorque(rpm);
	float throttle = 0.0f;
	if (m_limiterTimer <= throttle)
	{
		const float revs = m_velocity / m_maxRotations;
		if (revs > kLimiterFraction)
		{
			// the cut lasts 5 steps at 60 Hz (0.07 s counted down by 1/60): at a fast rate the same time, 5 / 60 s
			// (half a fast tick less, so the count ends on the tick that fills it)
			m_limiterTimer = SeTickRate::N() == 1.0f ? 0.07f : 5.0f / 60.0f - 0.5f * SeTickRate::Dt();
		}
		throttle = (1.0f - m_idleThrottle) * m_throttle + m_idleThrottle;
		throttle = (throttle < 0.0f ? 0.0f : (throttle > 1.0f ? 1.0f : throttle));
	}
	else      // the limiter's cut: no throttle
	{
		m_limiterTimer -= dt;
	}
	m_noTorqueScale = 0;
	m_torque = (m_maxTorque - m_minTorque) * throttle + m_minTorque;
}

// the throttle that gives a torque at the current revs (the idle throttle taken back out)
float CarEngine::GetThrottleForTorque(float torque) const
{
	const float rpm = m_velocity * kRadPerSecToRpm;
	const float minimum = GetMinTorque(rpm);
	float throttle = 1.0f;
	const float range = GetMaxTorque(rpm) - minimum;
	if (range != 0.0f)
	{
		throttle = (torque - minimum) / range;
	}
	const float span = 1.0f - m_idleThrottle;
	if (span == 0.0f)
	{
		return throttle;
	}
	const float result = (throttle - m_idleThrottle) / span;
	return (result < 0.0f ? 0.0f : (result > 1.0f ? 1.0f : result));
}
