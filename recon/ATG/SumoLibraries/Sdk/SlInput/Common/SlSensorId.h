#pragma once
// Hand-written: a sensor id as the touch/tilt gamepad keeps it (SlGamepadTouchTilt_Platform
// +0x598 the accelerometer, +0x5A8 the orientation sensor): a GUID that SetSensorA/SetSensorB
// fill as four words. Guessed: the names. Not verified against the
// running game.
#include <guiddef.h>

union SlSensorId
{
	GUID m_guid;
	unsigned int m_words[4];
};
