#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"

#include "SlCameraComponentShakeInstance.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlCameraComponentCommonClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlMathsConstants.h"

// 0x004A58C0: moves *value towards target by at most step

namespace
{
	const float kBumpInterval = 2.0f;
}

// SlCameraSpring::UpdateCritical(dt): a critically damped step of the spring (descriptive name; PC
// 0x004C9BB0 keeps it out of line, its only caller UpdateCollisionBump)
void SlCameraSpring::UpdateCritical(float dt)
{
	const float kd = m_stiffness * dt;
	const float decay = expf(-kd);
	const float offset = m_offset;
	const float a = offset * m_stiffness + m_speed;
	m_offset = (a * dt + offset) * decay;
	m_speed = (a * (1.0f - kd) - offset * m_stiffness) * decay;
	m_speed = m_maxSpeed < m_speed ? m_maxSpeed : (m_speed < -m_maxSpeed ? -m_maxSpeed : m_speed);
	m_offset = m_maxOffset < m_offset ? m_maxOffset : (m_offset < -m_maxOffset ? -m_maxOffset : m_offset);
}

void SlCameraComponentShakeInstance::UpdateCollisionBump(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position,
	const SlCameraComponentShakeDef& def)
{
	SlCameraSpring* const springs = m_bumpSprings;
	if (common.m_subjectChanged != 0)
	{
		m_bumpTimer = 0.0f;
		for (unsigned int i = 0; i < 3; ++i)
		{
			springs[i].m_speed = 0.0f;
			springs[i].m_offset = 0.0f;
		}
		return;
	}
	if (def.m_bBumpEnabled == 0)
	{
		return;
	}
	m_bumpTimer = common.m_dt + m_bumpTimer;
	using namespace SlSimdMath;
	// the bump's size per axis, then the springs' offsets; its w lane is only set by a bump (the
	// original adds whatever the local holds)
	SlVector4 out;
	const SlSimdMath::SlVector4& impulse = common.m_pSubject->m_impulse;
	if (m_bumpTimer > kBumpInterval)
	{
		const float lengthSq = LengthSq3(SlVec(impulse)).X();
		if (lengthSq > 1.0f)
		{
			const SlVector4 kick = SlVec(def.m_vBumpVelMul) * SlVec(impulse) * SlVec(g_SlVector4_NegativeOne);
			out = Abs(SlVec(kick));
			for (unsigned int i = 0; i < 3; ++i)
			{
				if (kick[i] * springs[i].m_speed < 0.0f || fabsf(springs[i].m_speed) < out[i])
				{
					springs[i].m_speed = kick[i];
					m_bumpTimer = 0.0f;
				}
			}
		}
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		springs[i].m_stiffness = def.m_fBumpSpringStr;
		springs[i].m_damping = 0.0f;
		// clamped to the bump spring limit, the lower bound tested first
		springs[i].m_speed = springs[i].m_speed < -(&def.m_vBumpMaxSpringVel.X())[i] ? -(&def.m_vBumpMaxSpringVel.X())[i] : (springs[i].m_speed > (&def.m_vBumpMaxSpringVel.X())[i] ? (&def.m_vBumpMaxSpringVel.X())[i] : springs[i].m_speed);
		springs[i].UpdateCritical(common.m_dt);
		out[i] = springs[i].m_offset;
	}
	position = SlVec(out) + SlVec(position);
}

void SlCameraComponentShakeInstance::UpdateCollisionLean(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position,
	const SlCameraComponentShakeDef& def)
{
	if (common.m_subjectChanged != 0)
	{
		m_leanTimer = 0.0f;
		m_lean = 0.0f;
		m_leanSide = 0.0f;
		return;
	}
	if (def.m_bEnabled == 0)
	{
		return;
	}
	const SlCameraSubject* const subject = common.m_pSubject;
	if (subject->m_sideHit > 0.01f)
	{
		if (m_lean == 0.0f)
		{
			m_leanSide = subject->m_impulse.X() < 0.0f ? -1.0f : 1.0f;
		}
		m_leanTimer = 0.0f;
	}
	if (m_leanTimer < def.m_fLeanMinTimer)
	{
		SlMoveTowards(&m_lean, m_leanSide, def.m_fLeanGrow * common.m_dt);
	}
	else
	{
		SlMoveTowards(&m_lean, 0.0f, def.m_fLeanDecay * common.m_dt);
	}
	m_leanTimer = common.m_dt + m_leanTimer;
	position = SlSimdMath::SlVec::Splat(m_lean) * SlSimdMath::SlVec(def.m_vLeanOffset) + SlSimdMath::SlVec(position);
}

void SlCameraComponentShakeInstance::UpdateSpeedShake(const SlCameraComponentCommon& common, SlSimdMath::SlMatrix4& matrix, const SlCameraComponentShakeDef& def)
{
	if (common.m_subjectChanged != 0)
	{
		m_speedNoise.m_previousPitch = 0.0f;
		m_speedNoise.m_previousYaw = 0.0f;
		m_speedNoise.m_previousRoll = 0.0f;
		m_speedNoise.m_time = 0.0f;
		m_speedNoise.m_direction = 1.0f;
		return;
	}
	if (def.m_bEnabled == 0)
	{
		return;
	}
	const SlCameraSubject* const subject = common.m_pSubject;
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	const float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(subject->m_velocity))).X() * 2.2367573f;
	const float slope = subject->m_slopeAngle;
	float sway;
	if (slope < 0.0f)
	{
		sway = SlUnitRatio(fabsf(slope), 0.0f, def.m_fDownhillAngleForMaxShake) * def.m_fSpeedMaxAngleAtMaxShakeDownhill;
	}
	else
	{
		sway = SlUnitRatio(fabsf(slope), 0.0f, def.m_fUphillAngleForMaxShake) * def.m_fSpeedMaxAngleAtMaxShakeUphill;
	}
	const float extra = def.m_fSpeedMaxAngleAtMaxShakeBoost * subject->m_boostShake + sway;
	if (def.m_fSpeedMinSpeed < speed && 0.0f < def.m_fSpeedMaxSpeed - def.m_fSpeedMinSpeed)
	{
		float t = (speed - def.m_fSpeedMinSpeed) / (def.m_fSpeedMaxSpeed - def.m_fSpeedMinSpeed);
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		const float strength = def.m_fSpeedRateAtMaxSpeed * t * common.m_dt;
		float rate = (def.m_fSpeedMaxAngleAtMaxShake + extra) * kDegreesToRadians * t;
		if (!(rate > 0.0f))
		{
			rate = 0.0f;
		}
		m_speedNoise.Update(def.m_fSpeedPerlinNoise, strength, rate, yaw, pitch, roll);
	}
	// the camera turned about the point the focal distance along its view: taken into the pivot's frame,
	// rotated there (yaw, pitch, roll) and brought back
	const SlSimdMath::SlMat camera(matrix);
	const SlSimdMath::SlMat pivot(camera.r[0], camera.r[1], camera.r[2],
		SlSimdMath::SetW(SlSimdMath::SlVec::Splat(def.m_fSpeedFocalDistance) * SlSimdMath::SlVec(matrix.row[2]) + camera.r[3], SlSimdMath::SlVec(g_SlVector4_One)));
	SlSimdMath::SlMatrix4 inverse;
	SlSimdMath::InverseAffine(inverse, pivot);
	SlSimdMath::SlMatrix4 local;
	SlSimdMath::Transform(camera.r[0], inverse).Store(local.row[0]);
	SlSimdMath::Transform(camera.r[1], inverse).Store(local.row[1]);
	SlSimdMath::Transform(camera.r[2], inverse).Store(local.row[2]);
	SlSimdMath::Transform(camera.r[3], inverse).Store(local.row[3]);
	SlMatrix_RotateLocalY(yaw, local);
	SlMatrix_RotateLocalX(pitch, local);
	SlMatrix_RotateLocalZ(roll, local);
	matrix.row[0] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[0]), pivot);
	matrix.row[1] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[1]), pivot);
	matrix.row[2] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[2]), pivot);
	matrix.row[3] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[3]), pivot);
}

void SlCameraComponentShakeInstance::UpdateGenericShake(const SlCameraComponentCommon& common, SlSimdMath::SlMatrix4& matrix, const SlCameraComponentGenShakeDef& def, float weight)
{
	if (common.m_subjectChanged != 0)
	{
		m_genericNoise.m_previousPitch = 0.0f;
		m_genericNoise.m_previousYaw = 0.0f;
		m_genericNoise.m_previousRoll = 0.0f;
		m_genericNoise.m_time = 0.0f;
		m_genericNoise.m_direction = 1.0f;
		return;
	}
	if (def.m_bEnabled == 0)
	{
		return;
	}
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	weight = weight < 0.0f ? 0.0f : (weight > 1.0f ? 1.0f : weight);
	const float strength = def.m_fGenRateAtMaxSpeed * weight * common.m_dt;
	float rate = def.m_fGenMaxAngleAtMaxShake * kDegreesToRadians * weight;
	if (!(rate > 0.0f))
	{
		rate = 0.0f;
	}
	m_genericNoise.Update(def.m_fGenPerlinNoise, strength, rate, yaw, pitch, roll);
	// the camera turned about the point the focal distance along its view: taken into the pivot's frame,
	// rotated there (yaw, pitch, roll) and brought back
	const SlSimdMath::SlMat camera(matrix);
	const SlSimdMath::SlMat pivot(camera.r[0], camera.r[1], camera.r[2],
		SlSimdMath::SetW(SlSimdMath::SlVec::Splat(def.m_fGenFocalDistance) * SlSimdMath::SlVec(matrix.row[2]) + camera.r[3], SlSimdMath::SlVec(g_SlVector4_One)));
	SlSimdMath::SlMatrix4 inverse;
	SlSimdMath::InverseAffine(inverse, pivot);
	SlSimdMath::SlMatrix4 local;
	SlSimdMath::Transform(camera.r[0], inverse).Store(local.row[0]);
	SlSimdMath::Transform(camera.r[1], inverse).Store(local.row[1]);
	SlSimdMath::Transform(camera.r[2], inverse).Store(local.row[2]);
	SlSimdMath::Transform(camera.r[3], inverse).Store(local.row[3]);
	SlMatrix_RotateLocalY(yaw, local);
	SlMatrix_RotateLocalX(pitch, local);
	SlMatrix_RotateLocalZ(roll, local);
	matrix.row[0] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[0]), pivot);
	matrix.row[1] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[1]), pivot);
	matrix.row[2] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[2]), pivot);
	matrix.row[3] = SlSimdMath::Transform(SlSimdMath::SlVec(local.row[3]), pivot);
}
