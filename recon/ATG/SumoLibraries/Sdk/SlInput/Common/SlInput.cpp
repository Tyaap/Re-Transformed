#include "SlInput/Common/SlInput.h"
#include "SlInputDevice.h"
#include "SlInput/Common/SlInputEventHandler.h"
#include "SlCore/Common/SlStringT.h"
#include "SlInput/Common/SlInputEvent.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include <windows.h>
#include <string.h>
#include <new>
#include <vector>
#include "SlMemory/Common/SlMemory.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlGamepadVirtual_Platform.h"
#include "SlTiltSensorClasses.h"
#include "SlInputCallback.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputShaders.h"

#undef GetClassName   // SlInputDevice::GetClassName, not the user32 macro

namespace
{
	const unsigned int kNumFocusChannels = 9;
}

// the device lists (SlInput::Init makes them, SlInput::Shutdown deletes them)
SlInputDeviceVector* g_pInputDevices;                     // 0x00BC5E64
SlInputDeviceVector* g_pKeyboardDevices;                  // 0x00BC5E68
SlInputDeviceVector* SlInput::m_Device;                  // 0x00BC5E6C  SlInput::m_Device
SlInputDeviceVector* g_pMouseDevices;                     // 0x00BC5E70
SlInputEventHandler* SlInput::ms_pEventHandler;      // 0x00BC5E88
unsigned int SlInput::ms_uCurrentFocusChannel;                              // 0x00BC5E80  SlInput::ms_uCurrentFocusChannel

unsigned int SlInput::ms_uNumberOfFocusChannels;                                 // 0x00BC5E7C

// Once a frame (SeInputManager::OnPreUpdate): the platform first, then every device, then the
// callback handler if one is set.

unsigned int SlInput::ms_uMasterPowerMask;                                  // 0x00BC5E74  SlInput::ms_uMasterPowerMask

SlInputCallback* SlInput::ms_pCallbackHandler;   // 0x00BC5E8C  SlInput::ms_pCallbackHandler

// The user default material (two blobs) registered and unregistered on the render thread.
void SlUserDefaultMaterial_RegisterTask(SlRenderContext& context, void*)
{
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SlUserDefaultMaterial_data, g_SlUserDefaultMaterial_size, g_SlUserDefaultMaterial_data2,
		g_SlUserDefaultMaterial_size2);
}

void SlUserDefaultMaterial_UnregisterTask(SlRenderContext& context, void*)
{
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SlUserDefaultMaterial_data, g_SlUserDefaultMaterial_size, g_SlUserDefaultMaterial_data2,
		g_SlUserDefaultMaterial_size2);
}

void SlUserDefaultMaterial_QueueRegister()
{
	SlRenderer::QueueFunctionTask(&SlUserDefaultMaterial_RegisterTask, 0, 0);
}

void SlUserDefaultMaterial_QueueUnregister()
{
	SlRenderer::QueueFunctionTask(&SlUserDefaultMaterial_UnregisterTask, 0, 0);
}

void SlInput::SetEventHandler(SlInputEventHandler* handler)
{
	ms_pEventHandler = handler;
}

void SlInput::SendEvent(const SlInputDevice& device, SlInputEvent::SlEventType event, const SlStringT<char>& text)
{
	if (ms_pEventHandler != 0)
	{
		ms_pEventHandler->OnEvent(device, event, text);
	}
}

void SlInput::Update()
{
	SlInput_Platform::Update();
	for (SlInputDeviceVector::iterator it = m_Device->begin(); it != m_Device->end(); ++it)
	{
		(*it)->Update();
	}
	if (ms_pCallbackHandler != 0)
	{
		ms_pCallbackHandler->OnCallback(5);
	}
}

SlInputDevice* SlInput_GetMotionDevice(unsigned int index)
{
	const unsigned int count = static_cast<unsigned int>(g_pKeyboardDevices->size());
	if (count == 0 || index >= count)
	{
		return 0;
	}
	return (*g_pKeyboardDevices)[index];
}

void SlInput::RefreshPower()
{
	for (SlInputDeviceVector::iterator it = m_Device->begin(); it != m_Device->end(); ++it)
	{
		(*it)->RefreshPower();
	}
}

void SlInput::SetFocusChannel(unsigned int channel)
{
	if (channel < kNumFocusChannels && channel != ms_uCurrentFocusChannel)
	{
		for (SlInputDeviceVector::iterator it = m_Device->begin(); it != m_Device->end(); ++it)
		{
			(*it)->SetFocusChannel(channel);
		}
		ms_uCurrentFocusChannel = channel;
	}
}

void SlInput::Init()
{
	m_Device = new SlInputDeviceVector();
	g_pMouseDevices = new SlInputDeviceVector();
	g_pKeyboardDevices = new SlInputDeviceVector();
	g_pInputDevices = new SlInputDeviceVector();
	ms_uNumberOfFocusChannels = kNumFocusChannels;
	SlInput_Platform::Init();
	for (SlInputDeviceVector::iterator it = SlInput::m_Device->begin(); it != SlInput::m_Device->end(); ++it)
	{
		(*it)->Open();
	}
	for (SlInputDeviceVector::iterator it = SlInput::m_Device->begin(); it != SlInput::m_Device->end(); ++it)
	{
		(*it)->RefreshPower();
	}
}

void SlInput::Shutdown()
{
	ms_pEventHandler = 0;
	for (SlInputDeviceVector::iterator it = SlInput::m_Device->begin(); it != SlInput::m_Device->end(); ++it)
	{
		(*it)->Close();
		delete* it;
	}
	SlInput_Platform::Shutdown();
	delete m_Device;
	delete g_pMouseDevices;
	delete g_pKeyboardDevices;
	delete g_pInputDevices;
	// the lists cleared after (the four stores follow the last free, 0x0060F78A)
	m_Device = 0;
	g_pMouseDevices = 0;
	g_pKeyboardDevices = 0;
	g_pInputDevices = 0;
}

// the channel maps (each a count of {from, to} pairs)
void SlInputDevice::SetChannelMappings(unsigned int count, const unsigned int* pairs, unsigned int count2, const unsigned int* pairs2)
{
	m_numButtonPairs = count;
	m_numAnalogPairs = count2;
	for (unsigned int i = 0; i < m_numButtonPairs; ++i)
	{
		m_buttonPairs[i].m_from = pairs[i * 2];
		m_buttonPairs[i].m_to = pairs[i * 2 + 1];
	}
	for (unsigned int i = 0; i < m_numAnalogPairs; ++i)
	{
		m_analogPairs[i].m_from = pairs2[i * 2];
		m_analogPairs[i].m_to = pairs2[i * 2 + 1];
	}
}

// the virtual gamepad's defaults for a keyboard (HID key codes to buttons and sticks)
void SlGamepadVirtual_SetKeyboardDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device)
{
	pad->ClearMappings();
	pad->MapButton(device, 0x29, 4, 1, 0);
	pad->MapButton(device, 0x08, 0xC, 1, 0);
	pad->MapButton(device, 0xE4, 0xC, 1, 0);
	pad->MapButton(device, 0x14, 0xD, 1, 0);
	pad->MapButton(device, 0x09, 0xE, 1, 0);
	pad->MapAnalog(device, 0x2C, 8, 1, 0);
	pad->MapAnalog(device, 0xE1, 9, 1, 0);
	pad->MapAnalog(device, 0xE5, 9, 1, 0);
	pad->MapAnalog(device, 0x52, 2, 1, 0);
	pad->MapAnalog(device, 0x51, 3, 1, 0);
	pad->MapAnalog(device, 0x50, 0, 1, 0);
	pad->MapAnalog(device, 0x4F, 1, 1, 0);
	pad->MapAnalog(device, 0x04, 4, 1, 0);
	pad->MapAnalog(device, 0x07, 5, 1, 0);
	pad->MapAnalog(device, 0x1A, 6, 1, 0);
	pad->MapAnalog(device, 0x16, 7, 1, 0);
	pad->MapButton(device, 0x15, 0xB, 1, 0);
}

// the virtual gamepad's defaults for a pad (XInput button bits and axes)
void SlGamepadVirtual_SetGamepadDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device)
{
	pad->ClearMappings();
	pad->MapButton(device, 0x0001, 0, 1, 0);
	pad->MapButton(device, 0x0002, 1, 1, 0);
	pad->MapButton(device, 0x0004, 2, 1, 0);
	pad->MapButton(device, 0x0008, 3, 1, 0);
	pad->MapButton(device, 0x0400, 4, 1, 0);
	pad->MapButton(device, 0x0800, 5, 1, 0);
	pad->MapButton(device, 0x0100, 10, 1, 0);
	pad->MapButton(device, 0x0200, 0xB, 1, 0);
	pad->MapButton(device, 0x1000, 6, 1, 0);
	pad->MapButton(device, 0x4000, 8, 1, 0);
	pad->MapButton(device, 0x0010, 0xC, 1, 0);
	pad->MapButton(device, 0x0020, 0xD, 1, 0);
	pad->MapButton(device, 0x0040, 0xE, 1, 0);
	pad->MapButton(device, 0x0080, 0xF, 1, 0);
	pad->MapAnalog(device, 0xE, 8, 0, 0);
	pad->MapAnalog(device, 0x10, 9, 0, 0);
	pad->MapAnalog(device, 0, 0, 0, 1);
	pad->MapAnalog(device, 0, 1, 0, 0);
	pad->MapAnalog(device, 1, 2, 0, 0);
	pad->MapAnalog(device, 1, 3, 0, 1);
	pad->MapAnalog(device, 3, 4, 0, 1);
	pad->MapAnalog(device, 3, 5, 0, 0);
	pad->MapAnalog(device, 4, 6, 0, 0);
	pad->MapAnalog(device, 4, 7, 0, 1);
}

// a touch screen that is ready (Windows 7 and later: SM_DIGITIZER has NID_READY)
int IsTouchScreenAvailable()
{
	OSVERSIONINFOA version;
	version.dwOSVersionInfoSize = sizeof(version);
	GetVersionExA(&version);
	if (version.dwMajorVersion > 6 || (version.dwMajorVersion == 6 && version.dwMinorVersion >= 1))
	{
		if (static_cast<signed char>(GetSystemMetrics(SM_DIGITIZER)) < 0)
		{
			return 1;
		}
	}
	return 0;
}

// a device that is a real pad (none counts as one; the virtual, menu and touch tilt pads do not)
int SlInput_IsPhysicalGamepad(SlInputDevice* device)
{
	if (device != 0)
	{
		if (_stricmp(device->GetClassName(), "SlGamepadVirtual_Platform") == 0)
		{
			return 0;
		}
		if (_stricmp(device->GetClassName(), "SlGamepadMenu_Platform") == 0)
		{
			return 0;
		}
		if (_stricmp(device->GetClassName(), "SlGamepadTouchTilt_Platform") == 0)
		{
			return 0;
		}
	}
	return 1;
}
