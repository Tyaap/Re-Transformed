#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

#include "SlPhysics/Common/SlXML.h"
#include <math.h>
#include "SlArcadeDriftBaseClass.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

class SlXMLAttribute;

void SlArcadeDriftStickRateSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "StickRates", flags);
	SlXML::AccessF32(parent, "TurnRate_RateRange", &m_turnRateRateRange, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "TurnRate_OverRateAccel", &m_turnRateOverRateAccel, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "TurnRate_Accel_Steer", &m_turnRateAccelSteer, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(parent, "TurnRate_Accel_No_Steer", &m_turnRateAccelNoSteer, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessF32(parent, "TurnRate_Accel_CounterSteer", &m_turnRateAccelCounterSteer, flags, 0.0f, 60.0f, 0.1f);
}

void SlArcadeDriftExtraRateSetup::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "ExtraRates", flags);
	SlXML::AccessF32(parent, "ExtraRateStickAdjust", &m_stickAdjust, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "DistanceBeforeStart", &m_distanceBeforeStart, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(parent, "BlendInDistance", &m_blendInDistance, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(parent, "BlendInPower", &m_blendInPower, flags, 0.0f, 60.0f, 0.1f);
}

void SlArcadeDriftExtraRate::Reset()
{
	m_value = 0.0f;
}

// The stick (0 centre .. 1 full) moves the value: up while the stick is under half way, down
// beyond; past DistanceBeforeStart the extra rate blends in over BlendInDistance.
float SlArcadeDriftExtraRate::Update(const SlArcadeDriftExtraRateSetup& setup, float stick, float dt, float rate)
{
	const float s = fabsf(stick);
	double up;
	double down;
	if (s < 0.5f)
	{
		const float t = s + s;
		up = 1.0f - t;
		down = t * -1.0;
	}
	else
	{
		const float t = (s - 0.5f) + (s - 0.5f);
		up = (1.0f - t) * -1.0;
		down = t * -2.0;
	}
	const float change = static_cast<float>(up + down);
	m_value = change * dt * rate + m_value;
	if (m_value < 0.0f)
	{
		m_value = 0.0f;
	}
	float result = 0.0f;
	if (m_value > setup.m_distanceBeforeStart)
	{
		const float over = m_value - setup.m_distanceBeforeStart;
		float blend = 1.0f;
		if (over < setup.m_blendInDistance)
		{
			blend = over / setup.m_blendInDistance;
		}
		else
		{
			m_value = setup.m_blendInDistance + setup.m_distanceBeforeStart;
		}
		result = powf(blend, setup.m_blendInPower) * setup.m_stickAdjust;
	}
	return result;
}

void SlArcadeDriftExtraRate::DecTimer(float a, float b)
{
	if (m_value > 0.0f)
	{
		m_value = m_value - a * b * fabsf(-2.0f);
		if (m_value < 0.0f)
		{
			m_value = 0.0f;
		}
	}
}

// The power p for which a value halving its distance to the target each unit of time
// (start + (target - start) * 0.5^time) covers the same share of the range start..end as
// 0.5^p: log(share) / log(0.5); a share of 0 when the range is empty. The parameter names are
// guesses.
float SlArcadeDriftBase::GetPowerToKeepDefaultTheSame(float start, float target, float time, float end)
{
	const float range = end - start;
	float share;
	if (range > 0.0f)
	{
		const float halving = static_cast<float>(pow(0.5, static_cast<double>(time)));
		const float value = (target - start) * halving + start;
		const float covered = value - start;
		share = covered / range;
	}
	else
	{
		share = 0.0f;
	}
	const float logShare = static_cast<float>(log10(static_cast<double>(share)));
	const float logHalf = static_cast<float>(log10(0.5));
	return logShare / logHalf;
}

// The base's virtual functions (the class is in SlArcadeDriftBaseClass.h): the destructor only
// puts the vtable back; Reset resets the stick rate and the extra rate (InternalReset).
SlArcadeDriftBase::~SlArcadeDriftBase()
{
}

void SlArcadeDriftBase::Reset()
{
	InternalReset();
}

// The rate moves towards the stick. How fast depends on how far the stick is pushed: the accelerations
// for a counter steer, no steer and full steer blend from none through half way to full. Past the rate
// range a stick pushed further than the rate jumps to the range and accelerates with its distance.
// The rate keeps the sign of the direction; the time spent at a small rate or stick gives the ratio.
void SlArcadeDriftStickRate::Update(const SlArcadeDriftStickRateSetup& setup, float stick, float direction, float dt)
{
	const float kSmallRate = 1e-06f;
	const float stickSize = fabsf(stick);
	const float rateSize = fabsf(m_rate);
	float accel = setup.m_turnRateAccelNoSteer;
	if (stickSize < 0.5f)
	{
		const float blend = stickSize + stickSize;
		accel = (1.0f - blend) * setup.m_turnRateAccelCounterSteer + setup.m_turnRateAccelNoSteer * blend;
	}
	else if (stickSize > 0.5f)
	{
		const float blend = static_cast<float>((stickSize - 0.5) * 2.0);
		accel = (1.0f - blend) * setup.m_turnRateAccelNoSteer + setup.m_turnRateAccelSteer * blend;
	}
	const float previous = m_rate;
	if (setup.m_turnRateRateRange > rateSize || stickSize <= rateSize)
	{
		SlMoveTowards(&m_rate, stick, dt * accel);
	}
	if (setup.m_turnRateRateRange <= rateSize && rateSize < stickSize)
	{
		if (fabsf(previous) < setup.m_turnRateRateRange)
		{
			const float sign = m_rate < 0.0f ? -1.0f : 1.0f;
			m_rate = setup.m_turnRateRateRange * sign;
		}
		const float distance = fabsf(m_rate - stick) * setup.m_turnRateOverRateAccel;
		SlMoveTowards(&m_rate, stick, dt * accel * distance);
	}
	if (direction > 0.0f)
	{
		const float clamped = m_rate < kSmallRate ? kSmallRate : (m_rate > 1.0f ? 1.0f : m_rate);
		m_rate = clamped;
	}
	else
	{
		const float clamped = m_rate < -1.0f ? -1.0f : (m_rate > -kSmallRate ? -kSmallRate : m_rate);
		m_rate = clamped;
	}
	const float newSize = fabsf(m_rate);
	const float smaller = newSize < stickSize ? newSize : stickSize;
	if (smaller < 0.45f)
	{
		m_counterSteerTime += dt;
	}
	m_totalTime += dt;
	if (m_firstUpdate != 0)
	{
		if (m_totalTime > 0.0f)
		{
			float* ratio = &m_ratios[4];
			int count = 4;
			do
			{
				ratio[0] = ratio[-1];
				--ratio;
			} while (--count != 0);
		}
		m_firstUpdate = 0;
	}
	if (m_totalTime > 0.0f)
	{
		m_ratios[0] = m_counterSteerTime / m_totalTime;
	}
	else
	{
		m_ratios[0] = 0.0f;
	}
}
