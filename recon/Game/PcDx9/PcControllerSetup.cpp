// The player's controller file, Documents\SART\controllers.xml: the virtual gamepads with their
// digital and analogue channels (each channel names a device by its instance GUID), which device
// each menu pad listens to, and the two tilt sensors.

#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/SlXMLFileLoader.h"
#include "PcControllerSetup.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdio.h>
#include <windows.h>
#include "SlPhysics/Common/SlXml.h"
#include "Game/PcDx9/PcGameSettings.h"

// zero-initialised data of this file (formerly mirrored from the executable)
SlInputDevice* g_InputDevicesByPad[4];                                  // 0x00BC5EA4

// The real devices (every device SlInput found: keyboards, mice and pads, SlInput::m_Device) are
// kept as still to be mapped; the pads of the last session are removed.
void PcControllerSetup::FindPhysicalDevices()
{
	for (unsigned int i = 0; i < SlInput::m_Device->size(); ++i)
	{
		const unsigned int count = static_cast<unsigned int>(SlInput::m_Device->size());
		SlInputDevice* device = count != 0 && i < count ? (*SlInput::m_Device)[i] : 0;
		if (SlInput_IsPhysicalGamepad(device))
		{
			m_unmappedDevices.push_back(device);
		}
	}
	for (int i = static_cast<int>(g_pInputDevices != 0 ? g_pInputDevices->size() : 0) - 1; i >= 0; --i)
	{
		const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
		SlInputDevice* const pad = static_cast<unsigned int>(i) < count ? (*g_pInputDevices)[i] : 0;
		pad->Remove(false);
	}
	memset(&m_orientationSensor, 0, sizeof(m_orientationSensor));
	memset(&m_inclinometer, 0, sizeof(m_inclinometer));
}

// The devices no virtual gamepad took get one with the default mapping, the gamepads first, and
// the menu pads after those of the file listen to them. Four pads is the limit.
void PcControllerSetup::MapRemainingDevices()
{
	unsigned int menuIndex = m_numVirtualGamepads;
	for (unsigned int i = 0; i < m_unmappedDevices.size(); ++i)
	{
		if (SlInput::GetNumInputDevices() >= 4)
		{
			break;
		}
		SlInputDevice* const device = m_unmappedDevices[i];
		if (device->GetType() == SlInputDeviceType_Gamepad)
		{
			SlGamepadVirtual_Platform* const pad = new SlGamepadVirtual_Platform;
			if (pad->Init(SlInput::GetNumInputDevices()) == 0)
			{
				delete pad;
			}
			else
			{
				SlGamepadVirtual_SetGamepadDefaults(pad, device);
				if (menuIndex < 4)
				{
					SlGamepadMenu_Platform* const menu = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[menuIndex]);
					++menuIndex;
					if (menu != 0)
					{
						menu->SetGamepad(device);
						menu->m_lastUsed = SlInputDeviceType_Gamepad;
						menu->m_type = SlInputDeviceType_Gamepad;
						menu->SetKeyboard(0);
					}
				}
			}
		}
	}
	for (unsigned int i = 0; i < m_unmappedDevices.size(); ++i)
	{
		if (SlInput::GetNumInputDevices() >= 4)
		{
			break;
		}
		SlInputDevice* const device = m_unmappedDevices[i];
		if (device->GetType() == SlInputDeviceType_Keyboard)
		{
			SlGamepadVirtual_Platform* const pad = new SlGamepadVirtual_Platform;
			if (pad->Init(SlInput::GetNumInputDevices()) == 0)
			{
				delete pad;
			}
			else
			{
				SlGamepadVirtual_SetKeyboardDefaults(pad, device);
				if (menuIndex < 4)
				{
					SlGamepadMenu_Platform* const menu = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[menuIndex]);
					++menuIndex;
					if (menu != 0)
					{
						menu->SetKeyboard(device);
						menu->m_lastUsed = SlInputDeviceType_Keyboard;
						menu->m_type = SlInputDeviceType_Keyboard;
						menu->SetGamepad(0);
					}
				}
			}
		}
	}
}

int PcControllerSetup::ReadDigitalChannels(SlGamepadVirtual_Platform* pad, SlXMLAttribute* digital)
{
	for (unsigned int channel = 0; channel < 16; ++channel)
	{
		char name[0x80];
		_snprintf(name, sizeof(name), "channel_%d", channel);
		const SlStringT<char> channelName(name);
		for (unsigned int i = 0; i < digital->m_children.m_count; ++i)
		{
			if (digital->m_children[i]->m_name.CompareCaseInsensitive(channelName.AsChar()))
			{
				SlXMLAttribute* const instance = digital->m_children[i]->FindChildConst("device_instance");
				if (instance != 0)
				{
					SlStringT<char> text;
					text = instance->m_value;
					instance->m_type = SlXMLAttributeType_String;
					instance->m_pData = &text;
					GUID parsed;
					SlInputDevice* const device = SlInput_Platform::FindDevice(*PcGameSettings_ParseGuid(&parsed, text));
					unsigned int digitalInput;
					unsigned int inputChannel;
					if (digital->m_children[i] != 0)
					{
						Deserialise(digital->m_children[i], "digital_input", &digitalInput, 0.0f, 1.0f, 1.0f);
					}
					if (digital->m_children[i] != 0)
					{
						Deserialise(digital->m_children[i], "input_channel", &inputChannel, 0.0f, 10000.0f, 1.0f);
					}
					for (unsigned int k = 0; k < m_unmappedDevices.size(); ++k)
					{
						if (m_unmappedDevices[k] == device)
						{
							m_unmappedDevices.erase(m_unmappedDevices.begin() + k);
							break;
						}
					}
					pad->MapButton(device, inputChannel, channel, digitalInput, 0);
				}
			}
		}
	}
	return 1;
}

int PcControllerSetup::ReadAnalogueChannels(SlGamepadVirtual_Platform* pad, SlXMLAttribute* analogue)
{
	for (unsigned int channel = 0; channel < 10; ++channel)
	{
		char name[0x80];
		_snprintf(name, sizeof(name), "channel_%d", channel);
		const SlStringT<char> channelName(name);
		for (unsigned int i = 0; i < analogue->m_children.m_count; ++i)
		{
			if (analogue->m_children[i]->m_name.CompareCaseInsensitive(channelName.AsChar()))
			{
				SlXMLAttribute* const instance = analogue->m_children[i]->FindChildConst("device_instance");
				if (instance != 0)
				{
					SlStringT<char> text;
					text = instance->m_value;
					instance->m_type = SlXMLAttributeType_String;
					instance->m_pData = &text;
					GUID parsed;
					SlInputDevice* const device = SlInput_Platform::FindDevice(*PcGameSettings_ParseGuid(&parsed, text));
					unsigned int digitalInput;
					unsigned int invertInput;
					unsigned int inputChannel;
					if (analogue->m_children[i] != 0)
					{
						Deserialise(analogue->m_children[i], "digital_input", &digitalInput, 0.0f, 1.0f, 1.0f);
					}
					if (analogue->m_children[i] != 0)
					{
						Deserialise(analogue->m_children[i], "invert_input", &invertInput, 0.0f, 1.0f, 1.0f);
					}
					if (analogue->m_children[i] != 0)
					{
						Deserialise(analogue->m_children[i], "input_channel", &inputChannel, 0.0f, 10000.0f, 1.0f);
					}
					for (unsigned int k = 0; k < m_unmappedDevices.size(); ++k)
					{
						if (m_unmappedDevices[k] == device)
						{
							m_unmappedDevices.erase(m_unmappedDevices.begin() + k);
							break;
						}
					}
					pad->MapAnalog(device, inputChannel, channel, digitalInput, invertInput);
				}
			}
		}
	}
	return 1;
}

int PcControllerSetup::ReadVirtualGamepad(SlXMLAttribute* gamepad)
{
	SlGamepadVirtual_Platform* const pad = new SlGamepadVirtual_Platform;
	if (pad->Init(SlInput::GetNumInputDevices()) == 0)
	{
		delete pad;
		return 0;
	}
	SlXMLAttribute* const digital = gamepad->FindChildConst("digital");
	if (digital != 0 && ReadDigitalChannels(pad, digital) == 0)
	{
		return 0;
	}
	SlXMLAttribute* const analogue = gamepad->FindChildConst("analogue");
	if (analogue != 0 && ReadAnalogueChannels(pad, analogue) == 0)
	{
		return 0;
	}
	return 1;
}

GUID PcControllerSetup::ReadGuid(SlXMLAttribute* parent, const char* name)
{
	SlXMLAttribute* const attribute = parent->FindChildConst(name);
	if (attribute == 0)
	{
		const GUID none = { 0 };
		return none;
	}
	SlStringT<char> text;
	text = attribute->m_value;
	attribute->m_type = SlXMLAttributeType_String;
	attribute->m_pData = &text;
	GUID parsed;
	return *PcGameSettings_ParseGuid(&parsed, text);
}

void PcControllerSetup::ReadMenuController(SlXMLAttribute* root, unsigned int index)
{
	char name[0x80];
	_snprintf(name, sizeof(name), "menuController_%d", index);
	SlXMLAttribute* const controller = root->FindChildConst(name);
	if (controller == 0)
	{
		return;
	}
	SlXMLAttribute* const instance = controller->FindChildConst("menuDevice_instance");
	if (instance == 0)
	{
		return;
	}
	SlStringT<char> text;
	text = instance->m_value;
	instance->m_type = SlXMLAttributeType_String;
	instance->m_pData = &text;
	GUID parsed;
	SlInputDevice* const device = SlInput_Platform::FindDevice(*PcGameSettings_ParseGuid(&parsed, text));
	if (device == 0)
	{
		return;
	}
	SlGamepadMenu_Platform* const menu = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[index]);
	if (menu == 0)
	{
		return;
	}
	switch (device->GetType())
	{
	case SlInputDeviceType_Keyboard:
		menu->SetKeyboard(device);
		menu->m_lastUsed = SlInputDeviceType_Keyboard;
		menu->m_type = SlInputDeviceType_Keyboard;
		menu->SetGamepad(0);
		break;
	case SlInputDeviceType_Gamepad:
		menu->SetGamepad(device);
		menu->m_lastUsed = SlInputDeviceType_Gamepad;
		menu->m_type = SlInputDeviceType_Gamepad;
		menu->SetKeyboard(0);
		break;
	}
	if (index == 0)
	{
		SlInputDevice* const motion = SlInput_GetMotionDevice(0);
		if (motion != 0 && menu->m_pSubPads[1] == 0)
		{
			menu->SetKeyboard(motion);
		}
	}
}

void PcControllerSetup::ReadSetup(SlXMLAttribute* root)
{
	if (root != 0)
	{
		Deserialise(root, "num_devices", &m_numVirtualGamepads, 0.0f, 10000.0f, 1.0f);
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		ReadMenuController(root, i);
	}
	m_orientationSensor = ReadGuid(root, "OriSensor");
	m_inclinometer = ReadGuid(root, "Inclinometer");
	for (unsigned int i = 0; i < m_numVirtualGamepads; ++i)
	{
		char name[0x80];
		_snprintf(name, sizeof(name), "vgp_%d", i);
		SlXMLAttribute* const gamepad = root->FindChildConst(name);
		if (gamepad != 0 && ReadVirtualGamepad(gamepad) == 0)
		{
			break;
		}
	}
}

int PcControllerSetup::Load()
{
	FindPhysicalDevices();
	m_numVirtualGamepads = 0;
	wchar_t path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_PERSONAL, 0, 0, path) >= 0)
	{
		PathAppendW(path, L"\\SART\\controllers.xml");
		FILE* const file = _wfopen(path, L"rb");
		if (file != 0)
		{
			fseek(file, 0, SEEK_END);
			const size_t size = ftell(file);
			if (size != 0)
			{
				fseek(file, 0, SEEK_SET);
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				unsigned char* const data = static_cast<unsigned char*>(g_pGlobalAllocator->Alloc(size, 4, 1, 0));
				fread(data, size, 1, file);
				SlXMLFileLoader loader(data, size);
				SlXMLAttribute* const root = loader.FindAttribute("setup", 0);
				if (root != 0)
				{
					ReadSetup(root);
				}
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				g_pGlobalAllocator->Free(data, 1);
			}
			fclose(file);
		}
	}
	if (!(m_orientationSensor == GUID_NULL))
	{
		SlInput_Platform::SetTouchTiltSensorB(m_orientationSensor);
	}
	if (!(m_inclinometer == GUID_NULL))
	{
		SlInput_Platform::SetTouchTiltSensorA(m_inclinometer);
	}
	MapRemainingDevices();
	return 1;
}
