#pragma once
// Hand-written (docs/Overrides.csv: hand). A point that follows a target through a damped spring:
// its position and velocity. SlCameraComponentAccelInstance keeps two (+0x70 for the camera
// position, +0x90 for the look-at point) for the world-up position lag.
// Known: the layout (UpdateWorldUpPositionLag reads +0x0 and +0x10 of each, the reset
// sets the velocity to zero and the position to the target). Assumed: the names. Not verified
// against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct SlCameraLagSpring
{
	SlSimdMath::SlVector4 m_position;     // +0x00
	SlSimdMath::SlVector4 m_velocity;     // +0x10
};
