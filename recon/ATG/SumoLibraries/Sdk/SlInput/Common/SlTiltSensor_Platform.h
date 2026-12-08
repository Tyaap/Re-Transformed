#pragma once
#include "guiddef.h"

struct _GUID;

class SlTiltReader
{
public:
	SlTiltReader(struct _GUID, struct _GUID);  // 0x006194F0
	~SlTiltReader();  // 0x0075B850 (an empty body; called by SlGamepadTouchTilt_Platform::SetSensorA/B)
	void Calibrate();  // 0x0075B850 (an empty body, name guessed; called by SlGamepadTouchTilt_Platform::CalibrateTilt)
	void Update();  // 0x00619540

	float m_tilt[3]; // +0x0
	float m_acceleration[3]; // +0xC
	GUID m_orientationId; // +0x18
	GUID m_accelerometerId; // +0x28
};
