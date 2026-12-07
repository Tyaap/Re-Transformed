// An XInput pad (SlGamepadXbox_Platform, 0x5AC bytes) reads its XInput user
// index each update into an XINPUT_STATE while enabled and XInput is
// there, sends connected (2) / disconnected (0) events as that changes, and
// turns the state into the gamepad's: the buttons as they are, ten analogs (the triggers over
// 255, the sticks from 0 to 1, then A, X, Y and B as 0 / 1). Rumble (unless switched off)
// drives the two motors. A DirectInput device is an XInput pad when a Plug and Play
// device with "IG_" in its id has the product's vendor and product ids (the WMI check of the
// DirectX samples).
#define _WIN32_DCOM
#include "SlInput/Common/SlGamepadXbox_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include <windows.h>
#include <wbemidl.h>
#include <oleauto.h>
#include <wchar.h>
#include <stdio.h>
#include <xinput.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <new>
#include "SlCore/Common/SlStringT.h"
#include "SlGamepad.h"
#include "SlInput.h"
#include "SlInputDevice.h"

int g_SlInput_xinputAvailable = 1;                                       // 0x00B147B0
SlStringT<char> g_SlInput_disconnectedEvent(" Xbox360 Controller device has been removed. ");                               // 0x00BC60D4
SlStringT<char> g_SlInput_connectedEvent(" Xbox360 Controller device has been re-inserted. ");                                  // 0x00BC60F4
unsigned int g_SlGamepadXbox_ButtonPairs[28] = { 1, 1, 2, 2, 4, 4, 8, 8, 0x10, 0x400, 0x20, 0x800, 0x40, 0x100, 0x80, 0x200, 0x100, 0x1000, 0x200, 0x4000, 0x1000, 0x10, 0x2000, 0x80, 0x4000, 0x20, 0x8000, 0x40 }; // 0x00B15260
unsigned int g_SlGamepadXbox_AnalogPairs[20] = { 0, 0xE, 1, 0x10, 2, 0, 3, 1, 4, 3, 5, 4, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD }; // 0x00B152D0
unsigned int g_SlGamepadXbox_AnalogMappings[40] = { 0xE, SlInputAnalogMapping::kShape_DeadZone, 0x3DF0F0F1, 0xFFFFFFFF, 0x10, SlInputAnalogMapping::kShape_DeadZone, 0x3DF0F0F1, 0xFFFFFFFF, 0, SlInputAnalogMapping::kShape_Round, 0x3E754800, 1, 1, SlInputAnalogMapping::kShape_Round, 0x3E754800, 0, 3, SlInputAnalogMapping::kShape_Round, 0x3E87C400, 4, 4, SlInputAnalogMapping::kShape_Round, 0x3E87C400, 3, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B15320
extern const char* g_SlGamepadXbox_ButtonNames[16] = { "DPad Up", "DPad Down", "DPad Left", "DPad Right", "A", "X", "Y", "B", "Left Thumb", "Right Thumb", "Start", "Back", "Left Trigger", "Unknown", "Right Trigger", "Unknown" }; // 0x00B153C0  "DPad Up", ...
extern const char* g_SlGamepadXbox_AnalogNamesNegative[10] = {
	"Left Shoulder", "Right Shoulder", "L-Thumb Left", "L-Thumb Down",
	"R-Thumb Left", "R-Thumb Down", "A", "B",
	"X", "Y"
};          // 0x00B15400
extern const char* g_SlGamepadXbox_AnalogNames[10] = { "Left Shoulder", "Right Shoulder", "L-Thumb Right", "L-Thumb Up", "R-Thumb Right", "R-Thumb Up", "A", "B", "X", "Y" }; // 0x00B15428  "Left Shoulder", ...

SlGamepadXbox_Platform::SlGamepadXbox_Platform()
{
	m_userIndex = 0xFFFFFFFF;
}

void SlGamepadXbox_Platform::Open()
{
	m_present = 1;
	SlGamepad::Open();
}

void SlGamepadXbox_Platform::ProcessState()
{
	const XINPUT_GAMEPAD& pad = m_state.Gamepad;
	float analogs[10];
	analogs[0] = static_cast<float>(pad.bLeftTrigger) / 255.0f;
	analogs[1] = static_cast<float>(pad.bRightTrigger) / 255.0f;
	analogs[2] = (static_cast<float>(pad.sThumbLX) + 32768.0f) / 65535.0f;
	analogs[3] = (static_cast<float>(pad.sThumbLY) + 32768.0f) / 65535.0f;
	analogs[4] = (static_cast<float>(pad.sThumbRX) + 32768.0f) / 65535.0f;
	analogs[5] = (static_cast<float>(pad.sThumbRY) + 32768.0f) / 65535.0f;
	analogs[6] = (pad.wButtons & XINPUT_GAMEPAD_A) != 0 ? 1.0f : 0.0f;
	analogs[7] = (pad.wButtons & XINPUT_GAMEPAD_X) != 0 ? 1.0f : 0.0f;
	analogs[8] = (pad.wButtons & XINPUT_GAMEPAD_Y) != 0 ? 1.0f : 0.0f;
	analogs[9] = (pad.wButtons & XINPUT_GAMEPAD_B) != 0 ? 1.0f : 0.0f;
	SlGamepad::UpdateState(pad.wButtons, analogs);
}

void SlGamepadXbox_Platform::ResetStates()
{
	m_state.Gamepad.wButtons = 0;
	m_state.dwPacketNumber = 0;
	memset(&m_state.Gamepad, 0, sizeof(XINPUT_GAMEPAD));
	SlGamepad::ResetStates();
}

void SlGamepadXbox_Platform::SetDefaultRemapTable()
{
	SlInputDevice::SetChannelMappings(0xE, g_SlGamepadXbox_ButtonPairs, 0xA, g_SlGamepadXbox_AnalogPairs);
	SlInputDevice::SetButtonMappings(0xA, g_SlGamepadXbox_AnalogMappings);
}

const char* SlGamepadXbox_Platform::GetClassName() const
{
	return "SlGamepadXbox_Platform";
}

// the state read (the connection noted and announced), then turned into the pad's
void SlGamepadXbox_Platform::Update()
{
	memset(&m_state, 0, sizeof(XINPUT_STATE));
	if (m_enabled != 0 && g_SlInput_xinputAvailable != 0)
	{
		const unsigned int was = m_present;
		const unsigned int connected = XInputGetState(m_userIndex, &m_state) == ERROR_SUCCESS;
		m_present = connected;
		if (was != connected)
		{
			if (connected == 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Disconnected, g_SlInput_disconnectedEvent);
			}
			if (m_present != 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Connected, g_SlInput_connectedEvent);
			}
		}
	}
	ProcessState();
	SlGamepad::Update();
}

void SlGamepadXbox_Platform::Close()
{
	memset(&m_state, 0, sizeof(m_state));
	SlGamepad::Close();
}

// the pad for an enumerated device: its product name, the XInput user index and its instance GUID
int SlGamepadXbox_Platform::Init(const void* instanceIn, int user)
{
	const DIDEVICEINSTANCEA* const instance = static_cast<const DIDEVICEINSTANCEA*>(instanceIn);
	m_name = instance->tszProductName;
	m_userIndex = static_cast<DWORD>(user);
	m_instanceGuid = instance->guidInstance;
	Add();
	return 1;
}

int SlInput_IsXInputDevice(const GUID* productIn)
{
	const DWORD product = productIn->Data1;
	IWbemLocator* locator = 0;
	IEnumWbemClassObject* devices = 0;
	IWbemServices* services = 0;
	IWbemClassObject* found[20] = { 0 };
	DWORD returned = 0;
	bool isXInput = false;
	const bool cleanupCom = SUCCEEDED(CoInitialize(0));
	if (SUCCEEDED(CoCreateInstance(__uuidof(WbemLocator), 0, CLSCTX_INPROC_SERVER, __uuidof(IWbemLocator), reinterpret_cast<void**>(&locator))) && locator != 0)
	{
		BSTR space = SysAllocString(L"\\\\.\\root\\cimv2");
		if (space != 0)
		{
			BSTR className = SysAllocString(L"Win32_PNPEntity");
			BSTR deviceId = 0;
			if (className != 0 && (deviceId = SysAllocString(L"DeviceID")) != 0 && SUCCEEDED(locator->ConnectServer(space, 0, 0, 0, 0, 0, 0, &services)) && services != 0)
			{
				CoSetProxyBlanket(services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, 0, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, 0, EOAC_NONE);
				if (SUCCEEDED(services->CreateInstanceEnum(className, 0, 0, &devices)) && devices != 0)
				{
					while (!isXInput && SUCCEEDED(devices->Next(10000, 20, found, &returned)) && returned != 0)
					{
						for (DWORD i = 0; i < returned && !isXInput; ++i)
						{
							VARIANT id;
							if (SUCCEEDED(found[i]->Get(deviceId, 0, &id, 0, 0)) && id.vt == VT_BSTR && id.bstrVal != 0 && wcsstr(id.bstrVal, L"IG_") != 0)
							{
								DWORD vendorId = 0;
								DWORD productId = 0;
								const wchar_t* const vendor = wcsstr(id.bstrVal, L"VID_");
								if (vendor != 0 && swscanf_s(vendor, L"VID_%4X", &vendorId) != 1)
								{
									vendorId = 0;
								}
								const wchar_t* const productText = wcsstr(id.bstrVal, L"PID_");
								if (productText != 0 && swscanf_s(productText, L"PID_%4X", &productId) != 1)
								{
									productId = 0;
								}
								if ((productId << 16 | (vendorId & 0xFFFF)) == product)
								{
									isXInput = true;
								}
							}
							if (found[i] != 0)
							{
								found[i]->Release();
								found[i] = 0;
							}
						}
					}
				}
			}
			SysFreeString(space);
			if (deviceId != 0)
			{
				SysFreeString(deviceId);
			}
			if (className != 0)
			{
				SysFreeString(className);
			}
		}
	}
	for (unsigned int i = 0; i < 20; ++i)
	{
		if (found[i] != 0)
		{
			found[i]->Release();
			found[i] = 0;
		}
	}
	if (devices != 0)
	{
		devices->Release();
		devices = 0;
	}
	if (locator != 0)
	{
		locator->Release();
		locator = 0;
	}
	if (services != 0)
	{
		services->Release();
		services = 0;
	}
	if (cleanupCom)
	{
		CoUninitialize();
	}
	return isXInput;
}

// one motor (1 left, 0 right) at a strength from 0 to 1; any other motor stops both
void SlGamepadXbox_Platform::SetRumble(float strength, int motor)
{
	if (SlGamepad::ms_bDisableRumble != 0)
	{
		return;
	}
	XINPUT_VIBRATION vibration = { 0, 0 };
	if (motor == 1)
	{
		vibration.wLeftMotorSpeed = static_cast<WORD>(static_cast<int>(strength * 65535.0f));
		XInputSetState(m_userIndex, &vibration);
	}
	else if (motor == 0)
	{
		vibration.wRightMotorSpeed = static_cast<WORD>(static_cast<int>(strength * 65535.0f));
		XInputSetState(m_userIndex, &vibration);
	}
	// (any other motor value sets nothing)
}

void SlGamepadXbox_Platform::SetRumbleEX(float right, float left)
{
	if (SlGamepad::ms_bDisableRumble == 0)
	{
		XINPUT_VIBRATION vibration;
		ZeroMemory(&vibration, sizeof(vibration));
		vibration.wLeftMotorSpeed = static_cast<WORD>(static_cast<int>(left * 65535.0f));
		vibration.wRightMotorSpeed = static_cast<WORD>(static_cast<int>(right * 65535.0f));
		XInputSetState(m_userIndex, &vibration);
	}
}

// "Xbox n" for the Xbox 360 pad's names, else "Gamepad n"
SlStringT<char> SlGamepadXbox_Platform::GetDeviceFriendlyName() const
{
	const SlStringT<char>& name = m_name;
	SlStringT<char> result;
	if (name == "XBOX 360 For Windows (Controller)" || name == "Controller (XBOX 360 For Windows)")
	{
		result.Sprintf("Xbox %d", m_userIndex + 1);
	}
	else
	{
		result.Sprintf("Gamepad %d", m_userIndex + 1);
	}
	return result;
}

SlStringT<char> SlGamepadXbox_Platform::GetButtonFriendlyName(unsigned int button) const
{
	SlStringT<char> result;
	if (button < 0x10)
	{
		result.Sprintf("%s", g_SlGamepadXbox_ButtonNames[button]);
	}
	else
	{
		result.Sprintf("Button %d", button);
	}
	return result;
}

SlStringT<char> SlGamepadXbox_Platform::GetAnalogFriendlyName(unsigned int channel, bool negative) const
{
	SlStringT<char> result;
	if (channel < 10)
	{
		result.Sprintf("%s", negative ? g_SlGamepadXbox_AnalogNamesNegative[channel] : g_SlGamepadXbox_AnalogNames[channel]);
	}
	else
	{
		result.Sprintf("Analog Channel %d", channel);
	}
	return result;
}
