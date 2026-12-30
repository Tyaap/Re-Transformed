#pragma once
// A point that follows a target through a damped spring: its position and velocity. SlCameraComponentAccelInstance
// keeps two (for the camera position and for the look-at point) for the world-up position lag. Guessed: the names.
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct SlCameraLagSpring
{
	SlSimdMath::SlVector4 m_position; // +0x00
	SlSimdMath::SlVector4 m_velocity; // +0x10
	SlSimdMath::SlVector4 m_lastTarget;  // not in the original: the target at the last update
};
