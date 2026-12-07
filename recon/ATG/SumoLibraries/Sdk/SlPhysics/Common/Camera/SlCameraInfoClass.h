#pragma once
// Hand-written. SlPhysics' camera view: what a camera hands the renderer.
// Known: the layout (the SlCameraBase fields it copies; its copy moves three vectors and three
// floats; GameCamera keeps a pointer to the active camera's), the type name (the original's
// SlCameraComponentCollisionInstance::Update and SlCameraComponentRubberNeckInstance::Update take an
// SlCameraInfo&). Assumed: the member names. The class is 16-byte aligned; the
// padding stands for that alignment here.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlCameraInfo
{
public:
	// the default view: the eye at (1, 1, 1), looking at the origin, y up, 45 degrees, 0.1 to 20000
	// (the shared g_SlVector4_* constants: the original loads 0x00AA2700 / 0x00AA26E0 / 0x00AA27A0, no per-file copies)
	SlCameraInfo()
	{
		m_position = g_SlVector4_OneXYZ;
		m_lookAt = g_SlVector4_Zero;
		m_fov = 45.0f;
		m_nearClip = 0.1f;
		m_farClip = 20000.0f;
		m_up = g_SlVector4_YAxis;
	}

	SlCameraInfo& operator=(const SlCameraInfo& other);                     // 0x004D9ED0
	void Blend(const SlCameraInfo& to, float t, SlCameraInfo& out, int smooth) const;   // 0x007645A0

	SlSimdMath::SlVector4 m_position;     // +0x00 the eye
	SlSimdMath::SlVector4 m_lookAt;       // +0x10 the point looked at
	SlSimdMath::SlVector4 m_up;           // +0x20
	float m_fov;                            // +0x30
	float m_nearClip;                       // +0x34
	float m_farClip;                        // +0x38
};
