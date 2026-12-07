// The rubber neck: while the subject looks back the camera looks from behind its target (the
// distance away, past the subject, at the eye's height plus an offset) with the field of view that
// fits the subject's width. Starting (state 1) and stopping (state 3) to look back blend between the
// views over the blend time; state 2 is looking back, 0 not.
// Differs by design: written as an ordinary member.
#include "SlMemory/Common/SlMemory.h"
#include "SlCameraBlenderClass.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentRubberNeckInstance.h"
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	// one over the 16:9 aspect and radians to degrees, as the build's double constants
	const double kAspect = 1.0 / 1.7777778f;
}

// nonzero while the rubber neck has the view
int SlCameraComponentRubberNeckInstance::Update(float dt, const SlCameraSubject* subject, unsigned int, SlCameraInfo& info,
	float distance, const SlCameraComponentRubberNeckDef& def)
{
	using namespace SlSimdMath;
	if (subject->m_lookingBack != 0 && m_lookingBack == 0)
	{
		m_time = 0.0f;
		m_state = kState_BlendIn;
	}
	else if (subject->m_lookingBack == 0 && m_lookingBack != 0)
	{
		m_time = 0.0f;
		m_state = kState_BlendOut;
	}
	m_lookingBack = subject->m_lookingBack;
	if (m_state == kState_Off)
	{
		return 0;
	}

	// the look-back view: behind the target at the eye's height, the subject's width in view
	SlCameraInfo back;
	const SlVec target(subject->m_lookBackTarget);
	back.m_nearClip = info.m_nearClip;
	back.m_farClip = info.m_farClip;
	back.m_up = SlVec(g_SlVector4_YAxis);
	const float height = info.m_position.Y() + def.m_fPosYOffset;
	const SlVec origin(subject->m_transform.row[3]);
	(Normalise3(target - origin) * SlVec::Splat(distance) + origin).Store(back.m_position);
	back.m_position.Y() = height;
	float halfWidth = subject->m_size.Z() * def.m_fSubjectWidthMul;
	halfWidth = static_cast<float>(halfWidth * 0.5);
	const SlVector4 view = target - SlVec(back.m_position);
	float angle = halfWidth / Sqrt(LengthSq3(SlVec(view))).X();
	angle = atanf(angle);
	angle = angle + angle;
	angle = tanf(angle);
	angle = static_cast<float>(angle * kAspect);
	angle = atanf(angle);
	float fov = static_cast<float>(angle * static_cast<double>(kRadiansToDegrees));
	if (fov < def.m_fMinFov)
	{
		fov = def.m_fMinFov;
	}
	else if (fov > def.m_fMaxFov)
	{
		fov = def.m_fMaxFov;
	}
	target.Store(back.m_lookAt);
	back.m_fov = fov;

	if (def.m_fBlendTime != 0.0f && (m_state == kState_BlendIn || m_state == kState_BlendOut))
	{
		float t = m_time / def.m_fBlendTime;
		if (t < 0.0f)
		{
			t = 0.0f;
		}
		else if (t > 1.0f)
		{
			t = 1.0f;
		}
		if (m_state == kState_BlendOut)
		{
			t = 1.0f - t;
		}
		// looking back at the same distance as the view looks
		const SlVec look = Sqrt(LengthSq3(SlVec(info.m_lookAt) - SlVec(info.m_position)));
		(Normalise3(SlVec(view)) * SplatX(look) + SlVec(back.m_position)).Store(back.m_lookAt);
		SlCameraBlender blender;
		blender.SphericalBlend(t, info, back, 0);
		info.m_fov = blender.m_info.m_fov;
		info.m_nearClip = blender.m_info.m_nearClip;
		info.m_position = blender.m_info.m_position;
		info.m_lookAt = blender.m_info.m_lookAt;
		info.m_farClip = blender.m_info.m_farClip;
		info.m_up = blender.m_info.m_up;
	}
	else
	{
		info.m_position = back.m_position;
		info.m_fov = back.m_fov;
		info.m_lookAt = back.m_lookAt;
		info.m_up = back.m_up;
	}

	m_time = m_time + dt;
	if (m_time > def.m_fBlendTime)
	{
		if (m_state == kState_BlendIn)
		{
			m_state = kState_LookingBack;
			return 1;
		}
		if (m_state == kState_BlendOut)
		{
			m_state = kState_Off;
		}
	}
	return 1;
}
