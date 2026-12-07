#pragma once
// Hand-written. SlPhysics' camera blender (the original's SlCameraBlender.cpp):
// the view between two views (SphericalBlend, LinearBlend), kept in the blender.
// Known: the methods (the constructor, SphericalBlend(float, const SlCameraInfo&,
// const SlCameraInfo&, unsigned int), LinearBlend(float, const SlCameraInfo&, const SlCameraInfo&)),
// the size of the local (0x40 bytes) and its default view (the rubber neck's blend builds it
// the same as SlCameraBase's constructor gives its view). Assumed: the
// member name, that the blended view is all the blender holds.
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class SlCameraBlender
{
public:
	void SphericalBlend(float t, const SlCameraInfo& from, const SlCameraInfo& to, unsigned int flag);   // 0x004DB7B0 (from in ESI, to in EDI)

	SlCameraInfo m_info;                  // +0x00 the blended view
};
