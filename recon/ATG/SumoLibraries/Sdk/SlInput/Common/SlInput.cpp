#include "SlInput.h"
#include "SlInputDevice.h"
#include "SlInputEventHandler.h"
#include "SlCore/Common/SlStringT.h"
#include "SlInputEvent.h"
#include "SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlGamepadVirtual_Platform.h"
#include "SlTiltSensorClasses.h"
#include "SlInputCallback.h"
#include "SlInputShaders.h"
#include <windows.h>
#include <string.h>
#include <new>
#include <vector>

#undef GetClassName   // SlInputDevice::GetClassName, not the user32 macro

namespace
{
	const unsigned int kNumFocusChannels = 9;
}

// the device lists (SlInput::Init makes them, SlInput::Shutdown deletes them)
SlInputDeviceVector* g_pInputDevices;  // 0x00BC5E64
SlInputDeviceVector* g_pKeyboardDevices;  // 0x00BC5E68
SlInputDeviceVector* SlInput::m_Device;  // 0x00BC5E6C  SlInput::m_Device
SlInputDeviceVector* g_pMouseDevices;  // 0x00BC5E70
SlInputEventHandler* SlInput::ms_pEventHandler;  // 0x00BC5E88
unsigned int SlInput::ms_uCurrentFocusChannel;  // 0x00BC5E80  SlInput::ms_uCurrentFocusChannel

unsigned int SlInput::ms_uNumberOfFocusChannels;  // 0x00BC5E7C

unsigned int SlInput::ms_uMasterPowerMask;  // 0x00BC5E74  SlInput::ms_uMasterPowerMask

SlInputCallback* SlInput::ms_pCallbackHandler;  // 0x00BC5E8C  SlInput::ms_pCallbackHandler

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

// Once a frame (SeInputManager::OnPreUpdate): the platform first, then every device, then the
// callback handler if one is set.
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
		delete *it;
	}
	SlInput_Platform::Shutdown();
	delete m_Device;
	delete g_pMouseDevices;
	delete g_pKeyboardDevices;
	delete g_pInputDevices;
	// the list pointers are cleared once they are freed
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

// Not in the original: the input's views (SlInput.h)
#include <algorithm>
#include "SlPadChannelState.h"
#include "SlKeyboardRecord.h"
namespace
{
	struct SlInputView
	{
		SlInputDevice* m_pDevice;
		unsigned int m_keyboard;   // a keyboard (its keyboard records), else a pad (its pad records)
		unsigned int m_channel;    // the focus channel the views are of
		unsigned int m_valid;      // the other view holds the base view (or, while shown, the fast one)
		unsigned int m_shown;      // the base view is in the device
		// pads: the other view; the presses and releases since the last base view; the buttons held and the shaped
		// analogs then
		SlPadChannelState m_pad;
		unsigned int m_pendPressed;
		unsigned int m_pendReleased;
		unsigned int m_baseHeld;
		float m_baseAnalogs[32];
		// keyboards: the same by key
		SlKeyboardRecord m_key;
		unsigned char m_keyPendPressed[256];
		unsigned char m_keyPendReleased[256];
		unsigned char m_keyBaseDown[256];
	};
	std::vector<SlInputView*> g_SlInput_views;
	unsigned int g_SlInput_viewsOn;
	unsigned int g_SlInput_baseShown;

	bool SlInput_IsKeyboard(const SlInputDevice* device)
	{
		return g_pKeyboardDevices != 0 &&
			std::find(g_pKeyboardDevices->begin(), g_pKeyboardDevices->end(), device) != g_pKeyboardDevices->end();
	}

	SlInputView* SlInput_FindView(const SlInputDevice* device)
	{
		for (size_t i = 0; i < g_SlInput_views.size(); ++i)
		{
			if (g_SlInput_views[i]->m_pDevice == device)
			{
				return g_SlInput_views[i];
			}
		}
		return 0;
	}

	void SlInput_ClearView(SlInputView& view)
	{
		view.m_valid = 0;
		view.m_shown = 0;
		view.m_pendPressed = 0;
		view.m_pendReleased = 0;
		memset(view.m_keyPendPressed, 0, sizeof(view.m_keyPendPressed));
		memset(view.m_keyPendReleased, 0, sizeof(view.m_keyPendReleased));
	}

	// the device's record and the view's other one exchanged
	void SlInput_SwapView(SlInputView& view)
	{
		if (view.m_keyboard != 0)
		{
			std::swap(view.m_pDevice->m_pKeyboardRecords[view.m_channel], view.m_key);
		}
		else
		{
			std::swap(view.m_pDevice->m_pPadChannels[view.m_channel], view.m_pad);
		}
		view.m_shown ^= 1;
	}
}

void SlInput_SetViewsOn(unsigned int on)
{
	if (on == g_SlInput_viewsOn)
	{
		return;
	}
	SlInput_UseView(1);
	g_SlInput_viewsOn = on;
	for (size_t i = 0; i < g_SlInput_views.size(); ++i)
	{
		SlInput_ClearView(*g_SlInput_views[i]);
	}
}

void SlInput_ViewReset(SlInputDevice* device)
{
	SlInputView* const view = SlInput_FindView(device);
	if (view != 0)
	{
		// (shown or not, the device's record is the reset one: the other view is left behind)
		SlInput_ClearView(*view);
	}
}

void SlInput_EndRead(unsigned int baseRead)
{
	if (g_SlInput_viewsOn == 0 || SlInput::m_Device == 0)
	{
		return;
	}
	// (the reads run in the fast view)
	SlInput_UseView(1);
	// the devices read: the list's and the pads' menu pads (SlInput_Platform::Update reads them, the menus read their
	// presses)
	std::vector<SlInputDevice*> devices(SlInput::m_Device->begin(), SlInput::m_Device->end());
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlInputDevice* const pad = g_InputDevicesByPad[i];
		if (pad != 0 && std::find(devices.begin(), devices.end(), pad) == devices.end())
		{
			devices.push_back(pad);
		}
	}
	// views of devices gone are dropped
	for (size_t i = 0; i < g_SlInput_views.size();)
	{
		if (std::find(devices.begin(), devices.end(), g_SlInput_views[i]->m_pDevice) == devices.end())
		{
			delete g_SlInput_views[i];
			g_SlInput_views.erase(g_SlInput_views.begin() + i);
			continue;
		}
		++i;
	}
	for (std::vector<SlInputDevice*>::iterator it = devices.begin(); it != devices.end(); ++it)
	{
		SlInputDevice* const device = *it;
		const unsigned int keyboard = SlInput_IsKeyboard(device) ? 1u : 0u;
		if (keyboard == 0 && device->m_pPadChannels == 0)
		{
			continue;
		}
		SlInputView* view = SlInput_FindView(device);
		const unsigned int channel = device->GetCleanedFocusChannel(device->m_focusChannel);
		if (view == 0)
		{
			view = new SlInputView();
			view->m_pDevice = device;
			view->m_keyboard = keyboard;
			view->m_channel = channel;
			SlInput_ClearView(*view);
			g_SlInput_views.push_back(view);
		}
		if (view->m_channel != channel || view->m_keyboard != keyboard)
		{
			view->m_channel = channel;
			view->m_keyboard = keyboard;
			SlInput_ClearView(*view);
		}
		if (keyboard != 0)
		{
			const SlKeyboardRecord& live = device->m_pKeyboardRecords[channel];
			for (unsigned int key = 0; key < 256; ++key)
			{
				view->m_keyPendPressed[key] |= live.m_pressed[key] != 0 ? 1 : 0;
				view->m_keyPendReleased[key] |= live.m_released[key] != 0 ? 1 : 0;
			}
			if (baseRead == 0)
			{
				continue;
			}
			// the base view: the read's record with the presses and releases since the last one, its last keys those
			// down then
			SlKeyboardRecord& base = view->m_key;
			base = live;
			base.m_anyPressed = 0;
			base.m_anyReleased = 0;
			base.m_pressedKeys.clear();
			for (unsigned int key = 0; key < 256; ++key)
			{
				base.m_last[key] = view->m_valid != 0 ? view->m_keyBaseDown[key] : live.m_last[key];
				base.m_pressed[key] = view->m_keyPendPressed[key];
				base.m_released[key] = view->m_keyPendReleased[key];
				if (base.m_pressed[key] != 0)
				{
					base.m_pressedKeys.push_back(static_cast<unsigned char>(key));
				}
				base.m_anyPressed |= base.m_pressed[key];
				base.m_anyReleased |= base.m_released[key];
				view->m_keyBaseDown[key] = live.m_down[key] != 0 ? 1 : 0;
			}
			memset(view->m_keyPendPressed, 0, sizeof(view->m_keyPendPressed));
			memset(view->m_keyPendReleased, 0, sizeof(view->m_keyPendReleased));
		}
		else
		{
			const SlPadChannelState& live = device->m_pPadChannels[channel];
			view->m_pendPressed |= live.m_pressed;
			view->m_pendReleased |= live.m_released;
			if (baseRead == 0)
			{
				continue;
			}
			SlPadChannelState& base = view->m_pad;
			base = live;
			base.m_pressed = view->m_pendPressed;
			base.m_released = view->m_pendReleased;
			if (view->m_valid != 0)
			{
				base.m_repeating = live.m_held & view->m_baseHeld;
				base.m_analogChanged = 0;
				for (unsigned int i = 0; i < 32; ++i)
				{
					base.m_previousAnalogs[i] = view->m_baseAnalogs[i];
					base.m_analogChanged |= base.m_analogs[i] != view->m_baseAnalogs[i] ? 1u : 0u;
				}
			}
			view->m_baseHeld = live.m_held;
			memcpy(view->m_baseAnalogs, live.m_analogs, sizeof(view->m_baseAnalogs));
			view->m_pendPressed = 0;
			view->m_pendReleased = 0;
		}
		view->m_valid = 1;
	}
}

void SlInput_UseView(unsigned int fast)
{
	const unsigned int base = fast == 0 && g_SlInput_viewsOn != 0 ? 1u : 0u;
	if (base == g_SlInput_baseShown)
	{
		return;
	}
	g_SlInput_baseShown = base;
	for (size_t i = 0; i < g_SlInput_views.size(); ++i)
	{
		SlInputView& view = *g_SlInput_views[i];
		if (view.m_valid == 0 || view.m_shown == base)
		{
			continue;
		}
		const unsigned int channel = view.m_pDevice->GetCleanedFocusChannel(view.m_pDevice->m_focusChannel);
		if (channel != view.m_channel)
		{
			// the focus moved (SetFocusChannel resets the old channel): the views are of a channel no longer read
			SlInput_ClearView(view);
			continue;
		}
		SlInput_SwapView(view);
	}
}
