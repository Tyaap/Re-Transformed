// The PC input layer: DirectInput 8 enumerates the attached devices, each becoming a keyboard, a mouse, an XInput pad or a
// DirectInput pad unless a device was already made for its instance GUID.
// Keyboards and mice are the system ones (their GUIDs, emulated ones included); pads are joysticks, gamepads and the
// first-person devices with that subtype bit. A device that fails its Init is deleted. On Windows 7 and later a ready
// touch screen gets a touch pad. A tilt sensor is made for the accelerometers (the motion
// category and the 3D accelerometer type), and a touch screen or an accelerometer gets the touch tilt pad
// with the touch window registered (user32's touch functions, looked up by name, and the display kept in landscape).
// Four menu pads are made last.
#define DIRECTINPUT_VERSION 0x0800
#include "SlInput_Platform.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "SlInput/Common/SlGamepadXbox_Platform.h"
#include "SlInput/Common/SlGamepad_Platform.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlKeyboard_Platform.h"
#include "SlInput/Common/SlMouse_Platform.h"
#include "SlInput/Common/SlTiltSensorClasses.h"
#include "SlInput/Common/SlTouchPad_Platform.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlInput/Common/SlSensorKeys.h"
#include "SlCore/Common/SlStringT.h"
#include <dinput.h>
#include <string.h>
#include <atomic>
#include <new>
#include <sensors.h>
#include <vector>
#include <windows.h>
#include "SlCore/Common/SlDebug.h"

SlTiltSensor_Platform* g_SlInput_Platform_tiltSensor;  // 0x00BC5E98
SlTouchPad_Platform* g_SlInput_Platform_touchPad;  // 0x00BC5E9C
SlGamepadTouchTilt_Platform* g_pTouchScreenDevice;  // 0x00BC5EA0

IDirectInput8A* g_SlInput_Platform_directInput;  // 0x00BC5E90
int g_SlInput_Platform_xinputCount;  // 0x00BC5E94
FARPROC g_SlInput_Platform_SetDisplayAutoRotationPreferences;  // 0x00BC5EB4
FARPROC g_SlInput_Platform_GetTouchInputInfo;  // 0x00BC5EB8
FARPROC g_SlInput_Platform_CloseTouchInputHandle;  // 0x00BC5EBC
FARPROC g_SlInput_Platform_RegisterTouchWindow;  // 0x00BC5EC0
// the game window input is read for (INVALID_HANDLE_VALUE until Init)
HWND g_SlInput_Platform_window = static_cast<HWND>(INVALID_HANDLE_VALUE);  // 0x00B14838

// Not in the original: what the window procedure noted (SlInput_Platform.h). The size is width and height in one word,
// so the main thread never reads half of each.
namespace
{
	const unsigned long long kNoScreenSize = ~0ull;
	std::atomic<bool> g_SlInput_Platform_deviceChange(false);
	std::atomic<unsigned long long> g_SlInput_Platform_screenSize(kNoScreenSize);
}

void SlInput_Platform::NoteDeviceChange()
{
	g_SlInput_Platform_deviceChange.store(true);
}

void SlInput_Platform::NoteScreenSize(unsigned int width, unsigned int height)
{
	g_SlInput_Platform_screenSize.store(static_cast<unsigned long long>(width) << 32 | height);
}

void SlInput_Platform::ApplyScreenSize()
{
	if (g_SlInput_Platform_screenSize.load(std::memory_order_relaxed) == kNoScreenSize)
	{
		return;
	}
	const unsigned long long size = g_SlInput_Platform_screenSize.exchange(kNoScreenSize);
	SlTouchPad_Platform::SetScreenSize(static_cast<unsigned int>(size >> 32), static_cast<unsigned int>(size));
	if (g_SlInput_Platform_touchPad != 0)
	{
		g_SlInput_Platform_touchPad->SetTransform(0.0f, 0.0f, 1000.0f, 1000.0f, 0);
	}
}

// the platform's touch pad and pads read
void SlInput_Platform::Update()
{
	ApplyScreenSize();
	if (g_SlInput_Platform_deviceChange.load(std::memory_order_relaxed) && g_SlInput_Platform_deviceChange.exchange(false))
	{
		EnumerateDevices();
	}
	if (g_SlInput_Platform_touchPad != 0)
	{
		g_SlInput_Platform_touchPad->ProcessState();
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlInputDevice* const pad = g_InputDevicesByPad[i];
		if (pad != 0)
		{
			pad->Update();
		}
	}
}

void SlInput_Platform::Shutdown()
{
	if (g_SlInput_Platform_tiltSensor != 0)
	{
		delete g_SlInput_Platform_tiltSensor;
		g_SlInput_Platform_tiltSensor = 0;
	}
	if (g_SlInput_Platform_touchPad != 0)
	{
		delete g_SlInput_Platform_touchPad;
		g_SlInput_Platform_touchPad = 0;
	}
}

int IsTiltSensorAvailable()
{
	return g_SlInput_Platform_tiltSensor != 0 && g_SlInput_Platform_tiltSensor->GetSensorCount(SlTiltSensorKind_Orientation) > 0;
}

// the touch tilt pad's sensors (two sensor ids, each a GUID)
int SlInput_Platform::SetTouchTiltSensorB(GUID guid)
{
	if (g_pTouchScreenDevice != 0)
	{
		g_pTouchScreenDevice->SetSensorB(guid);
	}
	return 1;
}

int SlInput_Platform::SetTouchTiltSensorA(GUID guid)
{
	if (g_pTouchScreenDevice != 0)
	{
		g_pTouchScreenDevice->SetSensorA(guid);
	}
	return 1;
}

// the device made for an instance GUID (passed by value), 0 when there is none
SlInputDevice* SlInput_Platform::FindDevice(GUID guid)
{
	const GUID instance = guid;
	SlInputDeviceVector& devices = *SlInput::m_Device;
	const unsigned int count = static_cast<unsigned int>(devices.size());
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInputDevice* const device = i < count ? devices[i] : 0;
		const GUID made = device->m_instanceGuid;
		if (IsEqualGUID(made, instance))
		{
			return device;
		}
	}
	return 0;
}

void SlInput_Platform::CreateMenuGamepads()
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlGamepadMenu_Platform* const pad = new SlGamepadMenu_Platform();
		g_InputDevicesByPad[i] = pad;
		pad->Open();
	}
}

int __stdcall SlInput_Platform::EnumDevicesCallback(const DIDEVICEINSTANCEA* instance, void*)
{
	if (FindDevice(instance->guidInstance) != 0)
	{
		return DIENUM_CONTINUE;
	}
	const SlStringT<char> product(instance->tszProductName);
	const GUID& guid = instance->guidInstance;
	if (IsEqualGUID(guid, GUID_SysKeyboard) || IsEqualGUID(guid, GUID_SysKeyboardEm) || IsEqualGUID(guid, GUID_SysKeyboardEm2))
	{
		SlKeyboard_Platform* const keyboard = new SlKeyboard_Platform();
		if (keyboard->Init(instance) == 0)
		{
			delete keyboard;
		}
		return DIENUM_CONTINUE;
	}
	if (IsEqualGUID(guid, GUID_SysMouse) || IsEqualGUID(guid, GUID_SysMouseEm) || IsEqualGUID(guid, GUID_SysMouseEm2))
	{
		SlMouse_Platform* const mouse = new (kMemAlloc) SlMouse_Platform();
		if (mouse->Init(instance) == 0)
		{
			delete mouse;
		}
		return DIENUM_CONTINUE;
	}
	const unsigned char type = static_cast<unsigned char>(instance->dwDevType);
	if (type == DI8DEVTYPE_JOYSTICK || type == DI8DEVTYPE_GAMEPAD || (type == DI8DEVTYPE_KEYBOARD && (instance->dwDevType & DIDEVTYPE_HID) != 0))
	{
		if (SlInput_IsXInputDevice(&instance->guidProduct))
		{
			SlGamepadXbox_Platform* const pad = new (kMemAlloc) SlGamepadXbox_Platform();
			if (pad->Init(instance, g_SlInput_Platform_xinputCount) == 0)
			{
				delete pad;
			}
			else
			{
				++g_SlInput_Platform_xinputCount;
			}
		}
		else
		{
			SlGamepad_Platform* const pad = new (kMemAlloc) SlGamepad_Platform();
			if (pad->Init(instance) == 0)
			{
				delete pad;
			}
		}
	}
	return DIENUM_CONTINUE;
}

void SlInput_Platform::Init()
{
	// (a size noted before there is a touch pad is only stored)
	ApplyScreenSize();
	if (DirectInput8Create(GetModuleHandleA(0), DIRECTINPUT_VERSION, IID_IDirectInput8A, reinterpret_cast<void**>(&g_SlInput_Platform_directInput), 0) != 0
		|| g_SlInput_Platform_directInput == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlInput_Platform.cpp", 125);
		SlDebugPrintf(SlDebugLevel_Error, "SlInput_Platform::Init Could not create Direct Input interface\n");
		return;
	}
	g_SlInput_Platform_xinputCount = 0;
	g_SlInput_Platform_directInput->EnumDevices(0, &EnumDevicesCallback, 0, DIEDFL_ATTACHEDONLY);
	OSVERSIONINFOA version;
	version.dwOSVersionInfoSize = sizeof(version);
	GetVersionExA(&version);
	if (version.dwMajorVersion > 6 || (version.dwMajorVersion == 6 && version.dwMinorVersion >= 1))
	{
		if (static_cast<signed char>(GetSystemMetrics(SM_DIGITIZER)) < 0)
		{
			g_SlInput_Platform_touchPad = new (kMemAlloc) SlTouchPad_Platform();
		}
	}
	g_SlInput_Platform_tiltSensor = new SlTiltSensor_Platform();
	// the sensor types looked for (two GUIDs by value): the 3D accelerometer and the device orientation
	SlTiltSensor_Platform::Init(g_SlInput_Platform_tiltSensor, 2, SENSOR_TYPE_ACCELEROMETER_3D, SENSOR_TYPE_AGGREGATED_DEVICE_ORIENTATION);
	if (IsTouchScreenAvailable() || (g_SlInput_Platform_tiltSensor != 0 && g_SlInput_Platform_tiltSensor->GetSensorCount(SlTiltSensorKind_Orientation) > 0))
	{
		g_pTouchScreenDevice = new SlGamepadTouchTilt_Platform();
		g_pTouchScreenDevice->Open();
		g_pTouchScreenDevice->Add();
		const HMODULE user32 = GetModuleHandleA("user32.dll");
		if (user32 != 0)
		{
			g_SlInput_Platform_SetDisplayAutoRotationPreferences = GetProcAddress(user32, "SetDisplayAutoRotationPreferences");
			g_SlInput_Platform_GetTouchInputInfo = GetProcAddress(user32, "GetTouchInputInfo");
			g_SlInput_Platform_CloseTouchInputHandle = GetProcAddress(user32, "CloseTouchInputHandle");
			g_SlInput_Platform_RegisterTouchWindow = GetProcAddress(user32, "RegisterTouchWindow");
			if (g_SlInput_Platform_SetDisplayAutoRotationPreferences != 0)
			{
				reinterpret_cast<BOOL(WINAPI*)(int)>(g_SlInput_Platform_SetDisplayAutoRotationPreferences)(1);
			}
			if (g_SlInput_Platform_RegisterTouchWindow != 0)
			{
				reinterpret_cast<BOOL(WINAPI*)(HWND, ULONG)>(g_SlInput_Platform_RegisterTouchWindow)(g_SlInput_Platform_window, TWF_FINETOUCH | TWF_WANTPALM);
			}
		}
	}
	CreateMenuGamepads();
}

// the devices enumerated again (the XInput numbering from 0)
void SlInput_Platform::EnumerateDevices()
{
	if (g_SlInput_Platform_directInput == 0)
	{
		return;  // (not in the original: Init failed)
	}
	g_SlInput_Platform_xinputCount = 0;
	g_SlInput_Platform_directInput->EnumDevices(0, &EnumDevicesCallback, 0, 0);
}

// the instance GUID's destructor: empty, out of line (~SlInputDevice calls it)
SlGuid::~SlGuid()
{
}

// Not in the original: the side read (SlGamepadVirtual_Platform::BeginSideRead). What it changes, kept to put back:
// a pad's channel state and its pressed since focus mask (SlGamepad::UpdateState), its raw read; a keyboard's down
// and last key records (ProcessKeys; the edges are made in SlKeyboard::Update, which is not run) and its raw read;
// the virtual pad's own channel state and last used device.
namespace
{
	enum { kSideReadSources = 8 };
	enum { kSideRead_None, kSideRead_Keyboard, kSideRead_Xbox, kSideRead_DirectInput };

	struct SideReadSource
	{
		SlInputDevice* m_device;
		int m_kind;
		unsigned int m_channel;
		SlPadChannelState m_padState;
		unsigned int m_pressedSinceFocus;
		unsigned int m_keyDown[256];
		unsigned int m_keyLast[256];
		unsigned char m_keyState[256];
		XINPUT_STATE m_xboxState;
		DIJOYSTATE2 m_joyState;
	};

	struct SideRead
	{
		SlGamepadVirtual_Platform* m_pad;
		unsigned int m_channel;
		SlPadChannelState m_padState;
		unsigned int m_pressedSinceFocus;
		SlInputDevice* m_lastUsed;
		int m_lastUsedIsTouch;
		unsigned int m_count;
		SideReadSource m_sources[kSideReadSources];
	};

	SideRead g_SlInput_Platform_sideRead;

	int SlInput_Platform_SideReadKind(SlInputDevice* device)
	{
		const char* const name = device->GetClassName();
		if (strcmp(name, "SlKeyboard_Platform") == 0)
		{
			return kSideRead_Keyboard;
		}
		if (strcmp(name, "SlGamepadXbox_Platform") == 0)
		{
			return kSideRead_Xbox;
		}
		if (strcmp(name, "SlGamepad_Platform") == 0)
		{
			return kSideRead_DirectInput;
		}
		return kSideRead_None;
	}

	// a mapped device, once (saved, then read as its Update reads it: a failed or switched off read reads nothing
	// held), 0 if it is not read (a pad not present at the last update stays as that update left it)
	int SlInput_Platform_SideReadSource(SideRead& read, SlInputDevice* device)
	{
		if (device == 0)
		{
			return 0;
		}
		const bool reading = device->m_enabled != 0 && g_SlInput_xinputAvailable != 0;
		for (unsigned int i = 0; i < read.m_count; ++i)
		{
			if (read.m_sources[i].m_device == device)
			{
				return 0;
			}
		}
		const int kind = SlInput_Platform_SideReadKind(device);
		if (kind == kSideRead_None || read.m_count >= kSideReadSources)
		{
			return 0;
		}
		SideReadSource& source = read.m_sources[read.m_count];
		source.m_device = device;
		source.m_kind = kind;
		source.m_channel = device->GetCleanedFocusChannel(device->m_focusChannel);
		switch (kind)
		{
		case kSideRead_Keyboard:
		{
			SlKeyboard_Platform* const keyboard = static_cast<SlKeyboard_Platform*>(device);
			memcpy(source.m_keyState, keyboard->m_keyState, sizeof(source.m_keyState));
			memset(keyboard->m_keyState, 0, sizeof(keyboard->m_keyState));
			if (reading && keyboard->m_pDevice != 0 &&
				keyboard->m_pDevice->GetDeviceState(sizeof(keyboard->m_keyState), keyboard->m_keyState) < 0)
			{
				memset(keyboard->m_keyState, 0, sizeof(keyboard->m_keyState));
			}
			const SlKeyboardRecord& record = keyboard->m_pKeyboardRecords[source.m_channel];
			memcpy(source.m_keyDown, record.m_down, sizeof(source.m_keyDown));
			memcpy(source.m_keyLast, record.m_last, sizeof(source.m_keyLast));
			keyboard->ProcessKeys();
			break;
		}
		case kSideRead_Xbox:
		{
			SlGamepadXbox_Platform* const pad = static_cast<SlGamepadXbox_Platform*>(device);
			if (pad->m_present == 0)
			{
				return 0;
			}
			source.m_xboxState = pad->m_state;
			memset(&pad->m_state, 0, sizeof(XINPUT_STATE));
			if (reading && XInputGetState(pad->m_userIndex, &pad->m_state) != ERROR_SUCCESS)
			{
				memset(&pad->m_state, 0, sizeof(XINPUT_STATE));
			}
			source.m_padState = pad->m_pPadChannels[source.m_channel];
			source.m_pressedSinceFocus = pad->m_pressedSinceFocus;
			pad->ProcessState();
			break;
		}
		case kSideRead_DirectInput:
		{
			SlGamepad_Platform* const pad = static_cast<SlGamepad_Platform*>(device);
			if (pad->m_present == 0)
			{
				return 0;
			}
			source.m_joyState = pad->m_joyState;
			memset(&pad->m_joyState, 0, sizeof(DIJOYSTATE2));
			if (reading && pad->m_pDevice != 0)
			{
				pad->m_pDevice->Poll();
				if (pad->m_pDevice->GetDeviceState(sizeof(DIJOYSTATE2), &pad->m_joyState) < 0)
				{
					memset(&pad->m_joyState, 0, sizeof(DIJOYSTATE2));
				}
			}
			source.m_padState = pad->m_pPadChannels[source.m_channel];
			source.m_pressedSinceFocus = pad->m_pressedSinceFocus;
			pad->ProcessState();
			break;
		}
		}
		++read.m_count;
		return 1;
	}
}

int SlGamepadVirtual_Platform::BeginSideRead()
{
	SideRead& read = g_SlInput_Platform_sideRead;
	read.m_pad = this;
	read.m_count = 0;
	int any = 0;
	for (unsigned int i = 0; i < m_buttonMappings.size(); ++i)
	{
		any |= SlInput_Platform_SideReadSource(read, m_buttonMappings[i].m_device);
	}
	for (unsigned int i = 0; i < m_analogMappings.size(); ++i)
	{
		any |= SlInput_Platform_SideReadSource(read, m_analogMappings[i].m_device);
	}
	read.m_channel = GetCleanedFocusChannel(m_focusChannel);
	read.m_padState = m_pPadChannels[read.m_channel];
	read.m_pressedSinceFocus = m_pressedSinceFocus;
	read.m_lastUsed = m_pLastUsed;
	read.m_lastUsedIsTouch = m_lastUsedIsTouch;
	if (any != 0)
	{
		ProcessState();
	}
	return any;
}

void SlGamepadVirtual_Platform::EndSideRead()
{
	SideRead& read = g_SlInput_Platform_sideRead;
	if (read.m_pad != this)
	{
		return;
	}
	m_pPadChannels[read.m_channel] = read.m_padState;
	m_pressedSinceFocus = read.m_pressedSinceFocus;
	m_pLastUsed = read.m_lastUsed;
	m_lastUsedIsTouch = read.m_lastUsedIsTouch;
	for (unsigned int i = read.m_count; i-- > 0;)
	{
		SideReadSource& source = read.m_sources[i];
		switch (source.m_kind)
		{
		case kSideRead_Keyboard:
		{
			SlKeyboard_Platform* const keyboard = static_cast<SlKeyboard_Platform*>(source.m_device);
			SlKeyboardRecord& record = keyboard->m_pKeyboardRecords[source.m_channel];
			memcpy(record.m_down, source.m_keyDown, sizeof(source.m_keyDown));
			memcpy(record.m_last, source.m_keyLast, sizeof(source.m_keyLast));
			memcpy(keyboard->m_keyState, source.m_keyState, sizeof(source.m_keyState));
			break;
		}
		case kSideRead_Xbox:
		{
			SlGamepadXbox_Platform* const pad = static_cast<SlGamepadXbox_Platform*>(source.m_device);
			pad->m_pPadChannels[source.m_channel] = source.m_padState;
			pad->m_pressedSinceFocus = source.m_pressedSinceFocus;
			pad->m_state = source.m_xboxState;
			break;
		}
		case kSideRead_DirectInput:
		{
			SlGamepad_Platform* const pad = static_cast<SlGamepad_Platform*>(source.m_device);
			pad->m_pPadChannels[source.m_channel] = source.m_padState;
			pad->m_pressedSinceFocus = source.m_pressedSinceFocus;
			pad->m_joyState = source.m_joyState;
			break;
		}
		}
	}
	read.m_pad = 0;
	read.m_count = 0;
}
