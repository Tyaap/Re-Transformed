#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentAccelInstance.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SlCameraComponentAccel.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlCameraComponentCommonClass.h"
#include "SlCameraLagSpring.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

using SlSimdMath::SlVector4;

namespace
{
	const double kSpeedScale = static_cast<double>(2.2367573f);     // metres per second to miles per hour
	const double kMinSpeedChange = static_cast<double>(0.1f);

	// Not in the original, whose noise jumped to its next value at each of 60 updates a second: the landing's shake at a time
	// since the landing (seconds), on a curve through those values, each eased into the next.
	void LandShake_At(const SlCameraComponentAccelDef& def, float time, float& x, float& y, float& z)
	{
		const float kValuesPerSecond = 60.0f;
		const float at = time * kValuesPerSecond;
		const int before = static_cast<int>(at);
		SlCameraShakePerlinNoiseInstance noise;
		for (int i = 0; i <= before; ++i)
		{
			noise.Update(def.m_landShake, def.m_fLandShakeRate, 1.0f, x, y, z, 1.0f / kValuesPerSecond);
		}
		float nextX;
		float nextY;
		float nextZ;
		noise.Update(def.m_landShake, def.m_fLandShakeRate, 1.0f, nextX, nextY, nextZ, 1.0f / kValuesPerSecond);
		const float blend = (1.0f - cosf((at - static_cast<float>(before)) * kPi)) * 0.5f;
		x += (nextX - x) * blend;
		y += (nextY - y) * blend;
		z += (nextZ - z) * blend;
	}
}

void SlCameraComponentAccelInstance::UpdatePositionAcceleration(const SlCameraComponentCommon& common, SlVector4& position,
	SlVector4& lookAt, const SlCameraComponentAccelDef& def)
{
	const float dt = common.m_dt;
	if (common.m_subjectChanged != 0)
	{
		m_spring.m_speed = 0.0f;
		m_spring.m_offset = 0.0f;
		m_backOffset = 0.0f;
		m_upOffset = 0.0f;
	}
	if (def.m_bAllowAccelSpring != 0 && dt != 0.0f)
	{
		const SlCameraSubject* const subject = common.m_pSubject;
		const float speed = SlSimdMath::Dot3(SlSimdMath::SlVec(subject->m_velocity), SlSimdMath::SlVec(subject->m_transform.row[2])).X();
		const float acceleration = (speed - m_lastSpeed) / dt;
		m_lastSpeed = speed;
		if (common.m_subjectChanged == 0)
		{
			float push = 0.0f;
			if (kMinSpeedChange < fabsf(acceleration) && subject->m_slipAngle == 0.0f)
			{
				if (acceleration <= 0.0f)
				{
					push = -def.m_fWantedDistMulDecel * acceleration;
				}
				else
				{
					float fraction = static_cast<float>(speed * kSpeedScale / def.m_fWantedDistMaxMulSpeedAccel);
					if (fraction < 0.0f)
					{
						fraction = 0.0f;
					}
					else if (1.0f < fraction)
					{
						fraction = 1.0f;
					}
					push = (1.0f - fraction) * -def.m_fWantedDistMulAccel * acceleration;
				}
			}
			if (def.m_fDistMaxDist != 0.0f)
			{
				SlCameraSpring* const spring = &m_spring;
				spring->m_stiffness = def.m_fDistStrength;
				spring->m_damping = def.m_fDistDampening;
				spring->m_maxSpeed = def.m_fDistMaxVel;
				spring->m_maxOffset = def.m_fDistMaxDist;
				spring->Update(dt, push);
				const float ratio = m_spring.m_offset / def.m_fDistMaxDist;
				float positionLift = def.m_fAccelAdjustMul * ratio * def.m_fHeightAdjust;
				const float positionLiftLimit = fabsf(def.m_fHeightAdjust);
				if (-positionLiftLimit > positionLift)
				{
					positionLift = -positionLiftLimit;
				}
				else if (positionLift > positionLiftLimit)
				{
					positionLift = positionLiftLimit;
				}
				(SlSimdMath::SlVec(0.0f, positionLift, m_spring.m_offset, 0.0f) + position).Store(position);
				float lookAtLift = ratio * def.m_fPitchAdjust * def.m_fAccelAdjustMul;
				const float lookAtLiftLimit = fabsf(def.m_fPitchAdjust);
				if (-lookAtLiftLimit > lookAtLift)
				{
					lookAtLift = -lookAtLiftLimit;
				}
				else if (lookAtLift > lookAtLiftLimit)
				{
					lookAtLift = lookAtLiftLimit;
				}
				(SlSimdMath::SlVec(0.0f, lookAtLift, 0.0f, 0.0f) + lookAt).Store(lookAt);
			}
		}
	}
	if (def.m_bAllowAccelPosition == 0 || common.m_subjectChanged != 0)
	{
		return;
	}
	const SlCameraSubject* const subject = common.m_pSubject;
	const float lean = subject->m_slopeAngle;
	float leanUp;
	float leanBack;
	if (0.0f <= lean)
	{
		const float amount = SlUnitRatio(fabsf(lean), 0.0f, def.m_fUphillAngleForMax);
		leanUp = amount * def.m_fMaxDistHeightOffsetUphill;
		leanBack = amount * def.m_fMaxDistDeltaOffsetUphill;
	}
	else
	{
		const float amount = SlUnitRatio(fabsf(lean), 0.0f, def.m_fDownhillAngleForMax);
		leanUp = amount * def.m_fMaxDistHeightOffsetDownhill;
		leanBack = amount * def.m_fMaxDistDeltaOffsetDownhill;
	}
	float sideways = 0.0f;
	const float boost = common.m_pSubject->m_boostAmount;
	if (boost < 0.0f)
	{
		sideways = -boost * def.m_fMaxDistOffsetOnBrake;
	}
	else if (0.0f < boost)
	{
		sideways = def.m_fMaxDistOffsetOnAccel * boost;
	}
	const float back = sideways - leanBack;
	// (SeTickRate: the original's rate * dt, the same after a second at any rate)
	const float share = SeTickRate::FractionOfRate(def.m_fSpeedMul, dt);
	SlMoveTowards(&m_backOffset, back, fabsf(m_backOffset - back) * share);
	SlMoveTowards(&m_upOffset, leanUp, fabsf(m_upOffset - leanUp) * share);
	(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(0.0f, -m_upOffset, m_backOffset, 0.0f)).Store(position);
}

void SlCameraComponentAccelInstance::UpdateJumpHeightOffset(const SlCameraComponentCommon& common, const SlSimdMath::SlMatrix4&,
	SlVector4& position, SlVector4& lookAt,
	const SlCameraComponentAccelDef& def, unsigned int landed)
{
	if (common.m_subjectChanged != 0)
	{
		m_climbRate = 0.0f;
		m_timeLanded = 0.0f;
		m_timeInAir = 0.0f;
		m_timeFalling = 0.0f;
		m_landWeight = 0.0f;
		m_landedCopy = 1.0f;
		m_shakeWeight = 0.0f;
		m_landSpring.m_speed = 0.0f;
		m_landSpring.m_offset = 0.0f;
		return;
	}
	if (def.m_bAllowJumpOffset == 0)
	{
		return;
	}
	if (common.m_pSubject->m_airTime > 0.0f && m_landedCopy >= 1.0f)
	{
		// in the air: rising (up and velocity agree) or falling
		float goal;
		float rate;
		if (SlSimdMath::Dot3(SlSimdMath::SlVec(common.m_pSubject->m_up), SlSimdMath::SlVec(common.m_pSubject->m_velocity)).X() < 0.0f)
		{
			goal = def.m_fFallingHeightOffset;
			rate = def.m_fFallingBlendSpeed;
			m_timeFalling = m_timeFalling + common.m_dt;
		}
		else
		{
			goal = -def.m_fRisingHeightOffset;
			rate = -def.m_fRisingBlendSpeed;
			m_timeFalling = 0.0f;
		}
		if (m_timeLanded > 0.0f)
		{
			m_climbRate = 0.0f;
			m_timeLanded = 0.0f;
		}
		const float climb = fabsf(goal - m_landSpring.m_offset) * rate;
		if (common.m_pSubject->m_airTime != 0.0f)
		{
			const float step = climb * m_climbRate < 0.0 ? def.m_fDecelerationRate * common.m_dt : def.m_fAccelerationRate * common.m_dt;
			SlMoveTowards(&m_climbRate, climb, step);
		}
		// (at the speed it asks for, its rate times the way left: an ease)
		SlMoveTowards(&m_landSpring.m_offset, goal, m_climbRate == climb
			? fabsf(goal - m_landSpring.m_offset) * SeTickRate::FractionOfRate(fabsf(rate), common.m_dt) : fabsf(m_climbRate) * common.m_dt);
		m_timeInAir = common.m_dt + m_timeInAir;
	}
	else
	{
		if (m_timeLanded == 0.0f)
		{
			// just landed: how long the fall took decides the landing weight
			if (m_landSpring.m_offset > 0.0f)
			{
				if (m_timeFalling > def.m_fLandingHeightTimeForMaxOffset)
				{
					m_landWeight = 1.0f;
				}
				else if (m_timeFalling < def.m_fLandingHeightTimeForMinOffset)
				{
					m_landWeight = 0.0f;
				}
				else
				{
					const float range = def.m_fLandingHeightTimeForMaxOffset - def.m_fLandingHeightTimeForMinOffset;
					m_landWeight = range > 0.0f ? (m_timeFalling - def.m_fLandingHeightTimeForMinOffset) / range : 0.0f;
					m_landWeight = m_landWeight < 0.0f ? 0.0f : (m_landWeight > 1.0f ? 1.0f : m_landWeight);
				}
			}
			else
			{
				m_landWeight = 0.0f;
			}
			m_shakeWeight = m_landWeight;
			// the landing lift from the target's vertical speed in its own frame
			const SlSimdMath::SlVector4 local = SlSimdMath::InverseRotate(SlSimdMath::SlVec(common.m_pSubject->m_velocity), common.m_pSubject->m_transform);
			const float localUp = local.Y();
			float lift = def.m_fLandingSpeedMul * localUp;
			const float lowest = -def.m_fLandingMaxSpeed;
			if (lowest > lift)
			{
				lift = lowest;
			}
			else if (def.m_fLandingMaxSpeed < lift)
			{
				lift = def.m_fLandingMaxSpeed;
			}
			m_landSpring.m_speed = m_landSpring.m_speed > lift ? lift : m_landSpring.m_speed;
			m_shakeTime = def.m_fLandShakeMaxTime;
		}
		if (landed != 0 && m_landSpring.m_speed < 0.0f && m_landSpring.m_offset < 0.0f)
		{
			m_landSpring.m_speed = 0.0f;
		}
		m_landSpring.m_stiffness = def.m_fLandingSpringStrength;
		m_landSpring.m_damping = m_landSpring.m_speed < 0.0f ? def.m_fLandingSpringDampening : def.m_fLandingSpringUpDampening;
		m_landSpring.Update(common.m_dt, 0.0f);
		if (m_landSpring.m_offset < 0.0f)
		{
			m_landWeight = 0.0f;
		}
		if (m_shakeTime > 0.0f && def.m_fLandShakeMaxTime > 0.0f && m_shakeWeight > 0.0f)
		{
			const float fade = m_shakeTime / def.m_fLandShakeMaxTime < 0.0f ? 0.0f : (m_shakeTime / def.m_fLandShakeMaxTime > 1.0f ? 1.0f : m_shakeTime / def.m_fLandShakeMaxTime);
			float y;
			float x;
			float z;
			LandShake_At(def, def.m_fLandShakeMaxTime - m_shakeTime, x, y, z);
			m_shakeTime = m_shakeTime - common.m_dt;
			const float scale = fade * m_shakeWeight;
			y = y * scale;
			x = x * scale;
			z = scale * z;
			position.X() = x + position.X();
			position.Y() = y + position.Y();
			position.Z() = z + position.Z();
			lookAt.X() = lookAt.X() + x;
			lookAt.Y() = y + lookAt.Y();
			lookAt.Z() = z + lookAt.Z();
		}
		m_timeLanded = m_timeLanded + common.m_dt;
		m_timeInAir = 0.0f;
		m_timeFalling = 0.0f;
		m_landedCopy = m_timeLanded;
	}
	position.Y() = position.Y() + m_landSpring.m_offset;
}

void SlCameraSpring::Update(float dt, float target)
{
	const float before = m_offset < -m_maxOffset ? -m_maxOffset : (m_offset > m_maxOffset ? m_maxOffset : m_offset);
	float offset = m_offset - target;
	SeTickRate::StepSpring(offset, m_speed, m_stiffness, m_damping, dt);
	m_offset = target + offset;
	if (fabsf(m_speed) > m_maxSpeed)
	{
		m_speed = m_speed > 0.0f ? m_maxSpeed : -m_maxSpeed;
		m_offset = before + m_speed * dt;
	}
	m_offset = m_offset < -m_maxOffset ? -m_maxOffset : (m_offset > m_maxOffset ? m_maxOffset : m_offset);
	if (fabsf(m_speed) < 0.01f)
	{
		m_speed = m_speed > 0.0f ? 0.01f : -0.01f;
	}
}

void SlCameraComponentAccelInstance::UpdateWorldUpPositionLag(const SlCameraComponentCommon& common, SlVector4& position,
	SlVector4& lookAt, const SlCameraComponentAccelDef& def)
{
	using namespace SlSimdMath;
	if (common.m_subjectChanged != 0)
	{
		SlVec(g_SlVector4_Zero).Store(m_positionLag.m_velocity);
		m_positionLag.m_position = m_positionLag.m_lastTarget = position;
		SlVec(g_SlVector4_Zero).Store(m_lookAtLag.m_velocity);
		m_lookAtLag.m_position = m_lookAtLag.m_lastTarget = lookAt;
		return;
	}
	if (def.m_bAllowUpLag == 0)
	{
		return;
	}
	const SlCameraSubject* const subject = common.m_pSubject;
	const SlVec up(subject->m_up);
	const SlVec forward(subject->m_transform.row[2]);
	const SlVec side = Normalise3(Cross3(up, Cross3(up, forward)));
	const SlVec upAxis = Normalise3(up);
	const SlVec across = Cross3(side, upAxis);
	const SlVec top = Cross3(across, side);
	const SlMat frame(side, top, across, SlVec(0.0f, 0.0f, 0.0f, 1.0f));
	const SlVec apply = TransformNormal(SlVec(def.m_fApplyXZ, def.m_fApplyY, def.m_fApplyXZ, 0.0f), frame);
	SlVector4* const targets[2] = { &position, &lookAt };
	SlCameraLagSpring* const lags[2] = { &m_positionLag, &m_lookAtLag };
	// not in the original: the spring in the target's own movement (SeTickRate::StepSpring), about the place it settles at
	// behind a target moving steadily, so the lag is the original's at any tick rate
	const float kUpdate = 1.0f / 60.0f;
	const float invDt = common.m_dt > 0.0f ? 1.0f / common.m_dt : 0.0f;
	const float settles = def.m_fLagStiffness > 0.0f ? def.m_fLagDamping / def.m_fLagStiffness - kUpdate : 0.0f;
	for (unsigned int i = 0; i < 2; ++i)
	{
		SlVector4& target = *targets[i];
		SlCameraLagSpring& lag = *lags[i];
		const SlVec speed = (SlVec(target) - SlVec(lag.m_lastTarget)) * SlVec::Splat(invDt);
		const SlVec behind = speed * SlVec::Splat(settles);
		SlVector4 place = SlVec(lag.m_position) - SlVec(lag.m_lastTarget) + behind;
		SlVector4 velocity = SlVec(lag.m_velocity) - speed;
		for (unsigned int axis = 0; axis < 3; ++axis)
		{
			SeTickRate::StepSpring((&place.X())[axis], (&velocity.X())[axis], def.m_fLagStiffness, def.m_fLagDamping, common.m_dt);
		}
		lag.m_lastTarget = target;
		(SlVec(target) - behind + SlVec(place)).Store(lag.m_position);
		(SlVec(velocity) + speed).Store(lag.m_velocity);
		SlVector4 pull;
		SlVec(g_SlVector4_Zero).Store(pull);
		const SlVec localVelocity = InverseRotate(SlVec(lag.m_velocity), frame);
		SlVector4 local;
		// (the original measured the way left before its step, and added the step to it)
		(InverseRotate(SlVec(target) - SlVec(lag.m_position), frame) + SlVec::Splat(2.0f * kUpdate) * localVelocity).Store(local);
		SlVector4 limits;
		SlVec(def.m_fMaxExtentXZ, def.m_fMaxExtentY, def.m_fMaxExtentXZ, 0.0f).Store(limits);
		if (fabsf(local.X()) > limits.X())
		{
			pull.X() = (local.X() < 0.0f ? -1.0f : 1.0f) * limits.X() - local.X();
		}
		if (fabsf(local.Y()) > limits.Y())
		{
			pull.Y() = (local.Y() < 0.0f ? -1.0f : 1.0f) * limits.Y() - local.Y();
		}
		if (fabsf(local.Z()) > limits.Z())
		{
			pull.Z() = (local.Z() < 0.0f ? -1.0f : 1.0f) * limits.Z() - local.Z();
		}
		const SlVec correction = TransformNormal(SlVec(pull), frame);
		(((SlVec(lag.m_position) - correction) - SlVec(target)) * apply + SlVec(target)).Store(target);
		lag.m_position = target;
	}
}
