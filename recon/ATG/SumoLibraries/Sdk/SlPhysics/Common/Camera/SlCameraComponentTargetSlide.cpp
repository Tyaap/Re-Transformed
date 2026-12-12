#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlCameraSaveLoad.h"
#include "SlCameraComponentTargetSlideInstance.h"
#include "SlCameraSubject.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCommonClass.h"
#include "SlCameraInfoClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include <math.h>

void SlCameraComponentTargetSlideInstance::Update(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& target,
	const SlCameraComponentTargetSlideDef& def)
{
	if (common.m_subjectChanged != 0)
	{
		SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_offset);
		return;
	}
	const float speed = common.m_pSubject->m_slipAngle;
	float share = fabsf(speed) / def.m_fTargetOffsetAngle;
	if (share < 0.0f)
	{
		share = 0.0f;
	}
	else if (share > 1.0f)
	{
		share = 1.0f;
	}
	const float side = common.m_pSubject->m_slipAngle < 0.0f ? -1.0f : 1.0f;
	const float wanted = -side * def.m_fTargetOffsetAmount * share;
	// a 60 Hz step's share for a step dt long (SeTickRate; at 60 Hz the original dt * rate)
	const float n = SeTickRate::NForDt(common.m_dt);
	m_offset[0] += (wanted - m_offset[0]) * (n == 1.0f ? common.m_dt * def.m_fRate : SeTickRate::Fraction(def.m_fRate / 60.0f, n));
	(SlSimdMath::SlVec(target) + SlSimdMath::SlVec(m_offset)).Store(target);
}

// a copy of another view: the three vectors, then the clip and field of view values
SlCameraInfo& SlCameraInfo::operator=(const SlCameraInfo& other)
{
	m_position = other.m_position;
	m_lookAt = other.m_lookAt;
	m_up = other.m_up;
	m_fov = other.m_fov;
	m_nearClip = other.m_nearClip;
	m_farClip = other.m_farClip;
	return *this;
}
