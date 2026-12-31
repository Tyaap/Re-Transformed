#pragma once
#include "SlMaths/Common/SlMathsConstants.h"

class SlCameraSpring
{
public:
	SlCameraSpring() : m_stiffness(1.0f), m_damping(1.0f), m_maxSpeed(SL_F32_MAX), m_maxOffset(SL_F32_MAX), m_speed(0.0f), m_offset(0.0f) {}
	void Update(float dt, float target);  // 0x004C6160
	void UpdateCritical(float dt);  // 0x004C9BB0

	float m_stiffness; // +0x0
	float m_damping; // +0x4
	float m_maxSpeed; // +0x8
	float m_maxOffset; // +0xC
	float m_speed; // +0x10
	float m_offset; // +0x14
};
