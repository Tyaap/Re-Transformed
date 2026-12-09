#pragma once
#include "SlSensorId.h"
#include "SlTiltSensor_Platform.h"
#include "SlGamepad.h"

struct _GUID;
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

class SlGamepadTouchTilt_Platform : public SlGamepad
{
public:
	SlGamepadTouchTilt_Platform();  // 0x00616010
	void SetSensorB(_GUID);  // 0x00616090
	void Update();  // 0x006161C0
	void CalibrateTilt();  // 0x006161F0
	void ProcessState();  // 0x00616200
	void SetDefaultRemapTable();  // 0x00616290
	const char* GetClassName() const;  // 0x006162C0
	void Open();  // 0x006162D0
	void SetSensorA(_GUID);  // 0x006164A0
	void Close();  // 0x0082AA10
	void ResetStates();  // 0x00611180

	SlSensorId m_accelerometerId; // +0x598
	SlSensorId m_orientationId; // +0x5A8
	SlTiltReader* m_pTiltReader; // +0x5B8
};
