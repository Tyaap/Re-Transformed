#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentFovInstance.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

void SlCameraComponentFovInstance::UpdateFOV(unsigned int reset, const SlCameraSubject* subject, const SlCameraComponentFovDef& def, float dt)
{
	const float range = def.m_fFovMaxSpeed - def.m_fFovMinSpeed;
	const float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(subject->m_velocity))).X();
	float t;
	if (range > 0.0f)
	{
		const float mph = speed * kMetresPerSecondToMph;
		t = (mph - def.m_fFovMinSpeed) / range;
	}
	else
	{
		t = 0.0f;
	}
	if (0.0f > t)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	const float fov = (1.0f - t) * def.m_fFovAtMinSpeed + def.m_fFovAtMaxSpeed * t;
	if (reset == 0)
	{
		if (def.m_mBEnabled == 0)
		{
			return;
		}
		if (0.0f < def.m_fFovLerpBackSpeed)
		{
			// a 60 Hz step's share for a step dt long (SeTickRate; at 60 Hz the original speed * dt)
			const float n = SeTickRate::NForDt(dt);
			const float share = n == 1.0f ? def.m_fFovLerpBackSpeed * dt : SeTickRate::FractionToTarget(def.m_fFovLerpBackSpeed / 60.0f, n);
			SlMoveTowards(&m_fov, fov, fabsf(m_fov - fov) * share);
			return;
		}
	}
	m_fov = fov;
}

void SlCameraComponentFovInstance::UpdateFOVDistance(float& distance, const SlCameraSubject*, const SlCameraComponentFovDef& def)
{
	if (def.m_mBEnabled == 0)
	{
		distance = 0.0f;
		return;
	}
	const float slow = static_cast<float>(def.m_fFovAtMinSpeed * static_cast<double>(kDegreesToRadians) * 0.5);
	const float tanSlow = tanf(slow);
	const float current = static_cast<float>(m_fov * static_cast<double>(kDegreesToRadians) * 0.5);
	const float tanCurrent = tanf(current);
	const float closer = 1.0f - tanSlow / tanCurrent;
	distance = closer;
	distance = closer * def.m_fFovAdjustScaleDistance;
}
