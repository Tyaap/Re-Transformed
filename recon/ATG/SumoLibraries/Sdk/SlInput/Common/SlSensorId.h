#pragma once
// A sensor id as the touch/tilt gamepad keeps it: a GUID that SetSensorA/SetSensorB fill as four words. Guessed: the names.
#include <guiddef.h>

union SlSensorId
{
	GUID m_guid;
	unsigned int m_words[4];
};
