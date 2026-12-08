#pragma once
// SlPhysics' camera blender: the view between two views (SphericalBlend), kept in the blender.
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlMaths/Common/SlSimd.h"

class SlCameraBlender
{
public:
	void SphericalBlend(float t, const SlCameraInfo& from, const SlCameraInfo& to, unsigned int flag);  // 0x004DB7B0

	SlCameraInfo m_info; // +0x00 the blended view
};
