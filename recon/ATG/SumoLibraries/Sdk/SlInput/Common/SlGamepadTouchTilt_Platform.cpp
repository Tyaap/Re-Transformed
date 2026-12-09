// The touch tilt pad (SlGamepadTouchTilt_Platform, 0x5BC bytes) is the pad a
// tablet plays with: the touch screen and a tilt reader made from the tilt
// sensor's first orientation sensor and first accelerometer; both are needed.
// Its six analogs are the reader's three tilt angles (z, y, x) and the acceleration; it has no
// buttons.
#include <windows.h>
#include <string.h>
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "SlGamepad.h"
#include "SlInputDevice.h"
#include "SlGamepadTouchTilt_Platform.h"
#include "SlTiltSensorClasses.h"
#include "SlTiltSensor_Platform.h"
#include "SlTouchPad_Platform.h"
#include "SlInputDevices.h"

unsigned int g_SlGamepadTouchTilt_ButtonPairs[20] = { 1, 1, 2, 2, 4, 4, 8, 8, 0x10, 0x10, 0x20, 0x20, 0x40, 0x40, 0x80, 0x80, 0x100, 0x400, 0x200, 0x800 }; // 0x00B14AA8
unsigned int g_SlGamepadTouchTilt_AnalogPairs[12] = { 0, 22, 1, 23, 2, 24, 3, 18, 4, 19, 5, 20 }; // 0x00B14AF8
unsigned int g_SlGamepadTouchTilt_AnalogMappings[24] =
{
	0x16, SlInputAnalogMapping::kShape_Direct, 0, 0,
	0x17, SlInputAnalogMapping::kShape_Direct, 0, 0,
	0x18, SlInputAnalogMapping::kShape_Direct, 0, 0,
	0x12, SlInputAnalogMapping::kShape_Direct, 0, 0,
	0x13, SlInputAnalogMapping::kShape_Direct, 0, 0,
	0x14, SlInputAnalogMapping::kShape_Direct, 0, 0,
}; // 0x00B14B28

SlGamepadTouchTilt_Platform::SlGamepadTouchTilt_Platform()
{
	m_accelerometerId.m_guid = GUID_NULL;
	m_orientationId.m_guid = GUID_NULL;
	m_pTiltReader = 0;
}

// the orientation sensor to use
void SlGamepadTouchTilt_Platform::SetSensorB(GUID guid)
{
	m_orientationId.m_guid = guid;
	if (m_pTiltReader != 0)
	{
		delete m_pTiltReader;
		m_pTiltReader = 0;
	}
	m_pTiltReader = new SlTiltReader(m_orientationId.m_guid, m_accelerometerId.m_guid);
}

void SlGamepadTouchTilt_Platform::Update()
{
	if (m_pTiltReader != 0)
	{
		m_pTiltReader->Update();
	}
	ProcessState();
	SlGamepad::Update();
}

void SlGamepadTouchTilt_Platform::Close()
{
	SlGamepad::Close();
}

void SlGamepadTouchTilt_Platform::ResetStates()
{
	SlGamepad::ResetStates();
}

// the tilt calibration
void SlGamepadTouchTilt_Platform::CalibrateTilt()
{
	if (m_pTiltReader != 0)
	{
		m_pTiltReader->Calibrate();
	}
}

// the reader's tilt (z, y, x) and acceleration as the six analogs
void SlGamepadTouchTilt_Platform::ProcessState()
{
	float analogs[32];
	memset(analogs, 0, sizeof(analogs));
	const SlTiltReader* const reader = m_pTiltReader;
	if (reader != 0)
	{
		analogs[0] = reader->m_tilt[2];
		analogs[1] = reader->m_tilt[1];
		analogs[2] = reader->m_tilt[0];
		analogs[3] = reader->m_acceleration[0];
		analogs[4] = reader->m_acceleration[1];
		analogs[5] = reader->m_acceleration[2];
	}
	SlGamepad::UpdateState(0, analogs);
}

void SlGamepadTouchTilt_Platform::SetDefaultRemapTable()
{
	SlInputDevice::SetChannelMappings(10, g_SlGamepadTouchTilt_ButtonPairs, 6, g_SlGamepadTouchTilt_AnalogPairs);
	SlInputDevice::SetButtonMappings(6, g_SlGamepadTouchTilt_AnalogMappings);
}

const char* SlGamepadTouchTilt_Platform::GetClassName() const
{
	return "SlGamepadTouchTilt_Platform";
}

// connected, on the touch screen, with the first orientation sensor and accelerometer (the reader
// only when there are both)
void SlGamepadTouchTilt_Platform::Open()
{
	m_present = 1;
	m_touchConnected = 1;
	m_pTouchPads[0] = g_SlInput_Platform_touchPad;
	if (g_SlInput_Platform_tiltSensor != 0)
	{
		if (g_SlInput_Platform_tiltSensor->GetSensorCount(SlTiltSensorKind_Orientation) > 0)
		{
			m_orientationId.m_guid = g_SlInput_Platform_tiltSensor->GetSensorId(0, SlTiltSensorKind_Orientation);
		}
		if (g_SlInput_Platform_tiltSensor != 0 && g_SlInput_Platform_tiltSensor->GetSensorCount(SlTiltSensorKind_Accelerometer) > 0)
		{
			m_accelerometerId.m_guid = g_SlInput_Platform_tiltSensor->GetSensorId(0, SlTiltSensorKind_Accelerometer);
		}
	}
	if (!(m_orientationId.m_guid == GUID_NULL) && !(m_accelerometerId.m_guid == GUID_NULL))
	{
		m_pTiltReader = new SlTiltReader(m_orientationId.m_guid, m_accelerometerId.m_guid);
	}
	SlGamepad::Open();
}

// the accelerometer to use
void SlGamepadTouchTilt_Platform::SetSensorA(GUID guid)
{
	m_accelerometerId.m_guid = guid;
	if (m_pTiltReader != 0)
	{
		delete m_pTiltReader;
		m_pTiltReader = 0;
	}
	m_pTiltReader = new SlTiltReader(m_orientationId.m_guid, m_accelerometerId.m_guid);
}
