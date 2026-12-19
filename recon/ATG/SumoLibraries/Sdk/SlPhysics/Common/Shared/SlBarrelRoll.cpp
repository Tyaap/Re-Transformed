#include "SlMemory/Common/SlMemory.h"
#include "SlBarrelRoll.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlAeroplane.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlStuntDirection.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

// a new stunt can start when none is running on the current axis or the running one is at
// least "fraction" of the way through
int SlBarrelRoll::GetCanTriggerStunt(float fraction) const
{
	if (m_ramps[m_axis].m_active != 0)
	{
		const float progress = m_ramps[m_axis].m_time / m_ramps[m_axis].m_duration;
		return progress >= fraction;
	}
	return 1;
}

void SlBarrelRoll::InvalidateCurrentStunt()
{
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_ramps[i].m_invalid[0] = 1;
		m_ramps[i].m_invalid[1] = 1;
	}
	m_stuntsInARow = 0;
	m_stuntsCompleted[0] = 0;
	m_stuntsCompleted[1] = 0;
	m_stuntsCompleted[2] = 0;
	m_stuntsCompleted[3] = 0;
}

void SlBarrelRoll::ResetNumStunts()
{
	m_numStunts = 0;
	m_stuntsInARow = 0;
	m_stuntsCompleted[0] = 0;
	m_stuntsCompleted[1] = 0;
	m_stuntsCompleted[2] = 0;
	m_stuntsCompleted[3] = 0;
}

// a contact against the offset (normal . offset below 0) drops the offset and the ramps' values
void SlBarrelRoll::DropOffsetAgainst(const SlSimdMath::SlVector4* normal)
{
	const float dot = SlSimdMath::Dot3(SlSimdMath::SlVec(*normal), SlSimdMath::SlVec(m_positionOffset)).X();
	if (dot > 0.0)
	{
		return;
	}
	if (dot < 0.0f)
	{
		SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_positionOffset);
		m_ramps[0].m_value = 0.0f;
		m_ramps[1].m_value = 0.0f;
		m_ramps[2].m_value = 0.0f;
	}
}

// a stunt of a type (0 / 1 roll, else up) on the next idle ramp from the current axis: its rate covers the stunt
// distance (the other one when "alternate") in the duration, the roll spins about "spin", and a roll right after the
// opposite roll keeps the previous ramp's amount at least 0.85.
void SlBarrelRoll::StartStunt(int type, float duration, float amount, const SlSimdMath::SlVector4* spin, float alternate, int pressedType)
{
	unsigned int axis = m_axis;
	SlBarrelRollRamp* ramp = 0;
	for (unsigned int i = 0; i < 3; ++i)
	{
		if (m_ramps[axis].m_active == 0)
		{
			ramp = &m_ramps[axis];
			break;
		}
		++axis;
		if (axis >= 3)
		{
			axis = 0;
		}
	}
	SlBarrelRollRamp& previous = m_ramps[axis > 0 ? axis - 1 : 2];
	if (ramp == 0)
	{
		return;
	}
	ramp->m_active = 1;
	ramp->m_scale = 1.0f;
	ramp->m_started = 0;
	ramp->m_invalid[0] = 0;
	ramp->m_time = 0.0f;
	ramp->m_invalid[1] = 0;
	ramp->m_type = type;
	ramp->m_pressedType = pressedType;
	ramp->m_duration = duration;
	ramp->m_angle = 0.0f;
	ramp->m_amount = amount;
	ramp->m_completeFraction = 0.85f;
	ramp->m_alternate = alternate;
	float distance = (type == eStuntDirection_Left || type == eStuntDirection_Right) ? m_stuntDistanceRoll : m_stuntDistanceUp;
	if (alternate != 0.0f)
	{
		distance = (type == eStuntDirection_Left || type == eStuntDirection_Right) ? m_stuntDistanceUp : m_stuntDistanceRoll;
	}
	ramp->m_value = duration > 0.0f ? (distance + distance) / duration : 0.0f;
	m_spinVelocity = *spin;
	if (previous.m_started != 0 && ((previous.m_type == eStuntDirection_Left && type == eStuntDirection_Right) ||
		(previous.m_type == eStuntDirection_Right && type == eStuntDirection_Left)))
	{
		previous.m_amount = previous.m_amount > static_cast<double>(0.85f) ? previous.m_amount : 0.85f;
	}
}

// CopyFrom takes another roll's setup: its spin, stunt counts and ramps (their values start at
// 0), then updates with no time.
void SlBarrelRoll::CopyFrom(SlBarrelRoll* other)
{
	if (other == 0)
	{
		return;
	}
	m_spinVelocity = other->m_spinVelocity;
	m_stuntsInARow = static_cast<unsigned int>(other->m_stuntsInARow);
	m_numStunts = static_cast<unsigned int>(other->m_numStunts);
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_stuntsCompleted[i] = other->m_stuntsCompleted[i];
	}
	for (int r = 0; r < 3; ++r)
	{
		m_ramps[r] = other->m_ramps[r];
		m_ramps[r].m_value = 0.0f;
		// not in the original: a stunt still waiting goes back to the direction pressed. A drifting plane turned it to
		// suit its bank, and the new body is not drifting: the original played a roll as a flip and a flip as a roll
		if (m_ramps[r].m_active != 0 && m_ramps[r].m_started == 0)
		{
			m_ramps[r].m_type = m_ramps[r].m_pressedType;
			m_ramps[r].m_alternate = 0.0f;
		}
	}
	// not in the original: the current ramp comes with the ramps. The original left it at the new body's 0, so a stunt
	// waiting on the third ramp at a transform did not start, and played after a later stunt instead
	m_axis = other->m_axis;
	Update(0.0f, 0);
}

// the roll of a body, reset, with a rate of 20 and no roll yet
SlBarrelRoll::SlBarrelRoll(SlBody* body)
{
	m_pBody = body;
	Reset();
	m_stuntDistanceRoll = 20.0f;
	m_stuntDistanceUp = 0.0f;
}

// no stunt, no offset or lean, the identity rotation spinning about y, and three idle ramps
void SlBarrelRoll::Reset()
{
	m_rollLean = 0.0f;
	m_spinVelocity = g_SlVector4_YAxis;
	m_pitchLean = 0.0f;
	m_stuntTimeRemaining = 0.0f;
	m_numStunts = 0;
	m_performingStunt = 0;
	m_sideAxis = g_SlVector4_Zero;
	m_upAxis = g_SlVector4_Zero;
	m_positionOffset = g_SlVector4_Zero;
	SlSimdMath::SlMat(g_SlMatrix4_Identity).Store(m_rotation);
	m_stuntsInARow = 0;
	m_stuntsCompleted[0] = 0;
	m_stuntsCompleted[1] = 0;
	m_stuntsCompleted[2] = 0;
	m_stuntsCompleted[3] = 0;
	for (int r = 0; r < 3; ++r)
	{
		SlBarrelRollRamp& ramp = m_ramps[r];
		ramp.m_offset = 0.0f;
		ramp.m_value = 0.0f;
		ramp.m_active = 0;
		ramp.m_scale = 0.0f;
		ramp.m_started = 0;
		ramp.m_time = 0.0f;
		ramp.m_invalid[0] = 0;
		ramp.m_duration = 0.0f;
		ramp.m_invalid[1] = 0;
		ramp.m_angle = 0.0f;
		ramp.m_type = 0;
		ramp.m_pressedType = 0;
		ramp.m_amount = 0.0f;
		ramp.m_completeFraction = 0.85f;
		ramp.m_alternate = 0.0f;
	}
	m_axis = 0;
}

// One step of the stunts: the ramp under way starts, and once past its share of the time the next may start. Each
// running ramp turns its lean through half a cosine wave and, when asked, pushes the body sideways or up and back
// through a full one; a ramp is cleared when its time is up. The rotation is the two leans together.
void SlBarrelRoll::Update(float dt, unsigned int moveBody)
{
	using namespace SlSimdMath;
	m_rollLean = 0.0f;
	m_pitchLean = 0.0f;
	m_stuntTimeRemaining = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_positionOffset);

	const SlVec spin(m_spinVelocity);
	Cross3(spin, SlVec(m_pBody->m_shapeTransform.row[2])).Store(m_sideAxis);
	(SlVec(m_sideAxis) - SlVec(m_spinVelocity) * Dot3Splat(SlVec(m_spinVelocity), SlVec(m_sideAxis))).Store(m_sideAxis);
	Normalise3(SlVec(m_sideAxis)).Store(m_sideAxis);
	m_upAxis = m_pBody->m_shapeTransform.row[1];

	if (m_ramps[m_axis].m_active != 0 && m_ramps[m_axis].m_started == 0)
	{
		m_ramps[m_axis].m_started = 1;
		++m_numStunts;
	}
	if (m_ramps[m_axis].m_started != 0)
	{
		const float fraction = m_ramps[m_axis].m_time / m_ramps[m_axis].m_duration;
		if (m_ramps[m_axis].m_amount < fraction)
		{
			++m_axis;
			if (m_axis >= 3)
			{
				m_axis = 0;
			}
		}
	}

	float totalTime = 0.0f;
	float totalDuration = 0.0f;
	m_performingStunt = 0;
	for (int i = 0; i < 3; ++i)
	{
		SlBarrelRollRamp& ramp = m_ramps[i];
		if (ramp.m_started != 0 || ramp.m_active != 0)
		{
			totalTime += ramp.m_time;
			totalDuration += ramp.m_duration;
			const float remaining = ramp.m_duration - ramp.m_time;
			m_stuntTimeRemaining = remaining < m_stuntTimeRemaining ? m_stuntTimeRemaining : remaining;
		}
		if (ramp.m_started == 0)
		{
			continue;
		}
		const float time = ramp.m_time + dt;
		ramp.m_time = time;
		// clamped to 0..1 (the fraction is worked out again where it is the result)
		const float progress = (time / ramp.m_duration < 0.0f) ? 0.0f : ((time / ramp.m_duration > 1.0f) ? 1.0f : time / ramp.m_duration);
		if (ramp.m_completeFraction < progress)
		{
			if (ramp.m_invalid[1] == 0 && ramp.m_invalid[0] == 0)
			{
				ramp.m_invalid[1] = 1;
				++m_stuntsInARow;
				++m_stuntsCompleted[ramp.m_type];
			}
		}
		else
		{
			m_performingStunt = 1;
		}
		const float swing = static_cast<float>(cos(static_cast<float>(progress * static_cast<double>(kPi))));
		const float halfSwing = static_cast<float>((swing - 1.0f) * -0.5);
		const float angle = static_cast<float>(halfSwing * 360.0);
		ramp.m_angle = angle;
		if (ramp.m_type == eStuntDirection_Right)
		{
			ramp.m_angle = angle * -1.0f;
		}
		if (ramp.m_time >= ramp.m_duration)
		{
			ramp.m_active = 0;
			ramp.m_started = 0;
			ramp.m_offset = 0.0f;
			ramp.m_invalid[0] = 0;
			ramp.m_value = 0.0f;
			ramp.m_invalid[1] = 0;
			ramp.m_scale = 0.0f;
			ramp.m_type = 0;
			ramp.m_pressedType = 0;
			ramp.m_time = 0.0f;
			ramp.m_duration = 0.0f;
			ramp.m_angle = 0.0f;
			ramp.m_amount = 0.0f;
			ramp.m_completeFraction = 0.85f;
			ramp.m_alternate = 0.0f;
		}
		else
		{
			if (ramp.m_type == eStuntDirection_Forward)
			{
				m_pitchLean += ramp.m_angle;
			}
			else if (ramp.m_type == eStuntDirection_Back)
			{
				m_pitchLean -= ramp.m_angle;
			}
			else
			{
				m_rollLean += ramp.m_angle;
			}
			if (0.0f < ramp.m_value && moveBody != 0)
			{
				float amount = ramp.m_scale;
				SlVec axis(m_sideAxis);
				if (ramp.m_type == eStuntDirection_Forward || ramp.m_type == eStuntDirection_Back)
				{
					axis = SlVec(m_upAxis);
					if (ramp.m_type == eStuntDirection_Back)
					{
						amount *= -1.0f;
					}
				}
				else if (ramp.m_alternate == 0.0f)
				{
					if (ramp.m_type == eStuntDirection_Right)
					{
						amount *= -1.0f;
					}
				}
				else
				{
					axis = spin * (ramp.m_alternate < 0.0f ? -1.0f : 1.0f);
				}
				const float turn = static_cast<float>(cos(static_cast<float>(progress * static_cast<double>(kTwoPi))));
				const float wave = static_cast<float>(1.0f - (turn + 1.0f) * 0.5);
				ramp.m_offset = wave * ramp.m_value * amount;
				(axis * ramp.m_offset + SlVec(m_positionOffset)).Store(m_positionOffset);
			}
		}
	}
	m_stuntProgress = totalDuration > 0.0f ? totalTime / totalDuration : 0.0f;

	// the roll about z then the pitch about x (degrees to half radians)
	const float rollRadians = static_cast<float>(-m_rollLean * static_cast<double>(kDegreesToRadians));
	const SlVec roll = QuaternionAxisAngle(SlVec(g_SlVector4_ZAxis), static_cast<float>(rollRadians * 0.5));
	const float pitchRadians = static_cast<float>(-m_pitchLean * static_cast<double>(kDegreesToRadians));
	const SlVec pitch = QuaternionAxisAngle(SlVec(g_SlVector4_XAxis), static_cast<float>(pitchRadians * 0.5));
	const SlVector4 quaternion = QuaternionProduct(pitch, roll);
	QuaternionStoreRows(quaternion, m_rotation);
	SlVec(g_SlVector4_WAxis).Store(m_rotation.row[3]);
}
