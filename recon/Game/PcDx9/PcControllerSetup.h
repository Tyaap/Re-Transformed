#pragma once
// Hand-written: the PC controller setup (My Documents\SART\controllers.xml). It lists the real pads
// and which of them no virtual gamepad of the file has taken; those get default virtual gamepads.
// Guessed: the names. Not verified against the running game.
#include <guiddef.h>
#include <vector>

class SlGamepadVirtual_Platform;
class SlInputDevice;
class SlXMLAttribute;

class PcControllerSetup
{
public:
	int Load();                                                                                 // 0x00416290

	void FindPhysicalDevices();                                                                 // 0x00415390
	void MapRemainingDevices();                                                                 // 0x004154E0
	void ReadSetup(SlXMLAttribute* root);                                                     // 0x00416090
	int ReadVirtualGamepad(SlXMLAttribute* gamepad);                                          // 0x00415EB0
	int ReadDigitalChannels(SlGamepadVirtual_Platform* pad, SlXMLAttribute* digital);       // 0x00415720
	int ReadAnalogueChannels(SlGamepadVirtual_Platform* pad, SlXMLAttribute* analogue);     // 0x00415AD0
	static GUID ReadGuid(SlXMLAttribute* parent, const char* name);                           // 0x004164A0
	static void ReadMenuController(SlXMLAttribute* root, unsigned int index);                 // 0x00416610

	std::vector<SlInputDevice*> m_unmappedDevices;  // +0x00
	unsigned int m_numVirtualGamepads;                  // +0x10
	GUID m_orientationSensor;                           // +0x14
	GUID m_inclinometer;                                // +0x24
};
