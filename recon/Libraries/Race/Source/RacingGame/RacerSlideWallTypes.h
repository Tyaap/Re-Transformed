#pragma once
// The slide-wall penetration solver's planes (Input / Output are nested in the class:
// RacerCollisionResponseSlideWall_Input.inl / _Output.inl).
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

// one plane of the penetration solver: a normal and the distance along it
struct RacerSlideWallPlane
{
	SlSimdMath::SlVector4 m_normal; // +0x00
	float m_distance; // +0x10
};
