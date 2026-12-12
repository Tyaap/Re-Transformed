#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentImpactInstance.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlCameraComponentCommonClass.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <math.h>

void SlCameraComponentImpactInstance::UpdateImpactShake(const SlCameraComponentCommon& common, const SlSimdMath::SlMatrix4& matrix, SlSimdMath::SlVector4& position,
	const SlCameraComponentImpactDef& def)
{
	if (common.m_subjectChanged != 0)
	{
		m_direction = g_SlVector4_Zero;
		m_kickTime = 0.0f;
		m_spring.m_speed = 0.0f;
		m_spring.m_offset = 0.0f;
		m_shakeAmplitude = 0.0f;
		m_active = 0;
		m_shakeDecay = 1.0f;
		m_shakeFade = 1.0f;
		m_shakeNoise.m_direction = 1.0f;
		m_shakeNoise.m_previousPitch = 0.0f;
		m_shakeNoise.m_previousYaw = 0.0f;
		m_shakeNoise.m_previousRoll = 0.0f;
		m_shakeNoise.m_time = 0.0f;
		SlSimdMath::SlMat::IdentityRows().Store(m_shakeMatrix);
		return;
	}
	if (def.m_bEnabled == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	const float* const velocity = &common.m_pSubject->m_shake.X();
	const float speedMph = static_cast<float>(Sqrt(LengthSq3(SlVec(velocity))).X() * static_cast<double>(kMetresPerSecondToMph));
	float shake = 0.0f;
	int kicked = 0;
	if (def.m_fImpactMinSpringSpeed < speedMph)
	{
		if (m_active == 0)
		{
			Normalise3(SlVec(velocity)).Store(m_direction);
			shake = SlUnitRatio(speedMph, 0.0f, def.m_fShakeSpeedDiffForMax);
			float kick = speedMph;
			if (def.m_fImpactMinSpringSpeed > kick)
			{
				kick = def.m_fImpactMinSpringSpeed;
			}
			else if (def.m_fImpactMaxSpringSpeed < kick)
			{
				kick = def.m_fImpactMaxSpringSpeed;
			}
			kick = kick * kMphToMetresPerSecond;
			if (kick < m_spring.m_speed)
			{
				kick = m_spring.m_speed;
			}
			kicked = 1;
			m_spring.m_speed = kick;
			m_active = 1;
			m_kickTime = 1.0f;
		}
		else
		{
			m_active = 1;
		}
	}
	if (m_spring.m_speed < 0.01f && m_spring.m_offset < 0.01f)
	{
		m_active = 0;
		m_spring.m_speed = 0.0f;
		m_spring.m_offset = 0.0f;
	}
	float kickTime = m_kickTime - common.m_dt;
	m_kickTime = kickTime;
	if (kickTime < 0.0f)
	{
		kickTime = 0.0f;
	}
	m_kickTime = kickTime;
	const bool pushing = m_spring.m_speed > 0.0f;
	m_spring.m_stiffness = pushing ? def.m_fImpactStiffnessIn : def.m_fImpactStiffnessOut;
	m_spring.m_damping = pushing ? def.m_fImpactDampingIn : def.m_fImpactDampingOut;
	m_spring.Update(common.m_dt, 0.0f);
	(InverseRotate(SlVec(m_direction), SlMat(matrix)) * SlVec::Splat(m_spring.m_offset) + SlVec(position)).Store(position);
	if (kicked != 0)
	{
		TriggerImpactShake(common, def, shake);
	}
	UpdateShake(common, def);
}

void SlCameraComponentImpactInstance::TriggerImpactShake(const SlCameraComponentCommon&, const SlCameraComponentImpactDef& def, float strength)
{
	if (def.m_bEnabled == 0)
	{
		return;
	}
	const float angle = def.m_fImpactMaxAngle * kDegreesToRadians;
	const float amplitude = angle > m_shakeAmplitude ? angle : m_shakeAmplitude;
	m_shakeAmplitude = strength * amplitude;
	m_shakeDecay = angle / (strength * def.m_fShakeDecayRate);
	m_shakeFade = def.m_fShakeFadeOnDuration > 0.0f ? 0.0f : 1.0f;
}

void SlCameraComponentImpactInstance::UpdateShake(const SlCameraComponentCommon& common, const SlCameraComponentImpactDef& def)
{
	const float dt = common.m_dt;
	if (m_shakeAmplitude > 0.0f)
	{
		const float fadeIn = def.m_fShakeFadeOnDuration;
		const float step = fadeIn == 0.0f ? 0.0f : (1.0f / fadeIn) * dt;
		const float fade = step + m_shakeFade;
		m_shakeFade = fade;
		if (fade >= 1.0f)
		{
			m_shakeFade = 1.0f;
			m_shakeAmplitude = m_shakeAmplitude - m_shakeDecay * dt;
		}
		if (m_shakeAmplitude < 0.0f)
		{
			m_shakeAmplitude = 0.0f;
		}
	}
	SlSimdMath::SlMat::IdentityRows().Store(m_shakeMatrix);
	if (!(m_shakeAmplitude > 0.0f))
	{
		return;
	}
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	// the noise clock moves the rate each 60 Hz step: a step dt long moves it that share (SeTickRate)
	const float n = SeTickRate::NForDt(dt);
	m_shakeNoise.Update(def.m_shakePerlin, def.m_fShakeRate * n, m_shakeFade * m_shakeAmplitude, yaw, pitch, roll, n);
	SlMatrix_RotateLocalY(yaw, m_shakeMatrix);
	SlMatrix_RotateLocalX(pitch, m_shakeMatrix);
	SlMatrix_RotateLocalZ(roll, m_shakeMatrix);
}
