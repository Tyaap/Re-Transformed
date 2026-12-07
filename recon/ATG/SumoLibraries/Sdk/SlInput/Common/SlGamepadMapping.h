#pragma once
// Hand-written: one mapping of a virtual gamepad (SlGamepadVirtual_Platform +0x598 analog
// mappings, +0x5A8 button mappings): a key, pad button or pad analog of a source device that
// drives a target button / analog of the virtual pad. Known from SlGamepadVirtual_Platform::
// MapButton / MapAnalog / IsMappedButtonDown / GetMappedAnalog. Guessed: the names. Not verified
// against the running game.
#include <vector>

class SlInputDevice;

struct SlGamepadMapping
{
	unsigned int m_target;          // +0x0  the virtual pad's button bit index / analog
	SlInputDevice* m_device;      // +0x4  the source device
	unsigned int m_source;          // +0x8  key, button bits or analog index
	unsigned int m_kind;            // +0xC  0: a pad analog, else buttons
	int m_invert;                   // +0x10 the analog negated
};
