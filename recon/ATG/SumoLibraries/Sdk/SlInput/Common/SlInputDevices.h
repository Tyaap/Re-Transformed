#pragma once
// The engine's input device lists (SlInput): vectors of the devices of each kind, made
// and destroyed by SlInput's start-up and shutdown. Declared once here so that every file names
// them with the same type.
#include <vector>

class SlInputDevice;
class SlTiltSensor_Platform;
class SlTouchPad_Platform;
class SlGamepadTouchTilt_Platform;

typedef std::vector<SlInputDevice*> SlInputDeviceVector;

// the PC platform's devices (SlInput_Platform.cpp makes them)
extern SlTiltSensor_Platform* g_SlInput_Platform_tiltSensor;  // 0x00BC5E98
extern SlTouchPad_Platform* g_SlInput_Platform_touchPad;  // 0x00BC5E9C
extern SlGamepadTouchTilt_Platform* g_pTouchScreenDevice;  // 0x00BC5EA0
extern SlInputDevice* g_InputDevicesByPad[4];  // 0x00BC5EA4  the gamepad of each pad
