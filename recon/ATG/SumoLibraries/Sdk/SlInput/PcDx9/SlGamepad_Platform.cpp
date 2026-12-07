#define DIRECTINPUT_VERSION 0x0800
#include "SlMemory/Common/SlMemory.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlGamepad_Platform.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlCore/Common/SlStringT.h"
#include <dinput.h>
#include <new>
#include <string.h>
#include <windows.h>
#include "SlCore/Common/SlDebug.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlGamepadXbox_Platform.h"

extern IDirectInput8A* g_SlInput_Platform_directInput;                      // 0x00BC5E90
extern HWND g_SlInput_Platform_window;                                      // 0x00B14838
int g_SlGamepad_Platform_exclusive = 1;                               // 0x00B14D58
unsigned int g_SlGamepad_Platform_XboxButtonPairs[28] = { 1, 0x10, 2, 0x80, 4, 0x20, 8, 0x40, 0x100, 0x100, 0x200, 0x200, 0x10, 0x1000, 0x20, 0x4000, 0x40, 0x800, 0x80, 0x400, 0x400, 1, 0x800, 8, 0x1000, 2, 0x2000, 4 }; // 0x00B14D60
unsigned int g_SlGamepad_Platform_XboxAnalogPairs[16] = { 0, 0, 1, 1, 2, 3, 3, 4, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD }; // 0x00B14DD0
unsigned int g_SlGamepad_Platform_ButtonPairs[48] = { 1, 0x10, 2, 0x80, 4, 0x20, 8, 0x40, 0x100, 0x100, 0x200, 0x200, 0x10, 0x1000, 0x20, 0x4000, 0x40, 0x800, 0x80, 0x400, 0x400, 1, 0x800, 8, 0x1000, 2, 0x2000, 4, 0, 0xE, 1, 0x10, 2, 0, 3, 1, 4, 3, 5, 4, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD }; // 0x00B14E10
unsigned int g_SlGamepad_Platform_X360AnalogPairs[20] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 0xE, 4, 0x10, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD }; // 0x00B14ED0
unsigned int g_SlGamepad_Platform_AnalogPairs[16] = { 0, 0, 1, 1, 4, 4, 5, 3, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD }; // 0x00B14F20
unsigned int g_SlGamepad_Platform_XboxAnalogMappings[32] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 1, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 0, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4, 4, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 3, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B14F60
unsigned int g_SlGamepad_Platform_X360AnalogMappings[40] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 1, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 0, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4, 4, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 3, 0xE, SlInputAnalogMapping::kShape_HalfPositive, 0, 0, 0x10, SlInputAnalogMapping::kShape_HalfNegative, 0, 0, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B14FE0
unsigned int g_SlGamepad_Platform_X360bAnalogMappings[40] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 1, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 0, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4, 4, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 3, 0x10, SlInputAnalogMapping::kShape_HalfNegative, 0, 0, 0xE, SlInputAnalogMapping::kShape_HalfPositive, 0, 0, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B15080
unsigned int g_SlGamepad_Platform_JoystickAnalogMappings[16] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 0, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 1, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 3, 4, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4 }; // 0x00B15120
unsigned int g_SlGamepad_Platform_PCLAnalogMappings[32] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 0, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 1, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 3, 4, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B15160
unsigned int g_SlGamepad_Platform_AnalogMappings[32] = { 0, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 1, 1, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 0, 3, SlInputAnalogMapping::kShape_Round, 0x3E19999A, 4, 4, SlInputAnalogMapping::kShape_RoundNegate, 0x3E19999A, 3, 0xA, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xB, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xC, SlInputAnalogMapping::kShape_Direct, 0, 0, 0xD, SlInputAnalogMapping::kShape_Direct, 0, 0 }; // 0x00B151E0
int g_SlGamepad_Platform_foreground;                                         // 0x00BC6090
SlStringT<char> g_SlGamepad_Platform_lostEvent(" Controller device lost focus, attempting acquire. ");                            // 0x00BC6094
SlStringT<char> g_SlGamepad_Platform_acquiredEvent(" Controller device had lost focus, focus re-acquired. ");                        // 0x00BC60B4
extern const GUID g_SlGamepad_Platform_JoystickProduct = { 0x06676666, 0x0000, 0x0000,{ 0x00, 0x00, 0x50, 0x49, 0x44, 0x56, 0x49, 0x44 } }; // 0x009EF88C (4 axis 16 button joystick)
extern const GUID g_SlGamepad_Platform_PCLGP100Product = { 0x10090E8F, 0x0000, 0x0000,{ 0x00, 0x00, 0x50, 0x49, 0x44, 0x56, 0x49, 0x44 } }; // 0x009EF930
extern const unsigned int g_SlGamepad_Platform_JoystickButtonPairs[28] = { 1, 0x40, 2, 0x80, 4, 0x10, 8, 0x20, 0x10, 0x2000, 0x20, 0x8000, 0x40, 0x1000, 0x80, 0x4000, 0x100, 0x800, 0x800, 0x400, 0x1000, 1, 0x2000, 8, 0x4000, 2, 0x8000, 4 }; // 0x009EF8A0
extern const unsigned int g_SlGamepad_Platform_JoystickAnalogPairs[8] = { 0, 0, 1, 1, 4, 3, 5, 4 }; // 0x009EF910
extern const unsigned int g_SlGamepad_Platform_PCLButtonPairs[40] = { 2, 0x40, 8, 0x80, 4, 0x10, 1, 0x20, 0x40, 0x2000, 0x80, 0x8000, 0x10, 0x1000, 0x20, 0x4000, 0x400, 0x800, 0x800, 0x400, 0x100, 0x100, 0x200, 0x200, 0x1000, 1, 0x2000, 8, 0x4000, 2, 0x8000, 4, 0x1000, 0, 0x2000, 3, 0x4000, 1, 0x8000, 2 }; // 0x009EF940
extern const unsigned int g_SlGamepad_Platform_PCLAnalogPairs[30] = { 0, 0, 1, 1, 5, 3, 4, 4, 6, 0xA, 7, 0xB, 8, 0xC, 9, 0xD, 0x61476C53, 0x6170656D, 0x6C505F64, 0x6F667461, 0x3A3A6D72, 0x6E65704F, 0x705F6D20, 0x69766544, 0x3E2D6563, 0x75716341, 0x20657269, 0x6C696146, 0x25286465, 0x297830 }; // 0x009EF9E0

void SlGamepad_Platform::Open()
{
	const int result = m_pDevice->Acquire();
	if (result < 0)
	{
		SlDebugPrintfNoLevel("SlGamepad_Platform::Open m_pDevice->Acquire Failed(%0x)", result);
	}
	m_present = result >= 0;
	SlGamepad::Open();
}

void SlGamepad_Platform::Close()
{
	if (m_pDevice != 0)
	{
		m_pDevice->Release();
	}
	SlGamepad::Close();
}

void SlGamepad_Platform::ProcessState()
{
	float analogs[32];
	memset(analogs, 0, sizeof(analogs));
	const DIJOYSTATE2& state = m_joyState;
	unsigned int buttons = 0;
	for (unsigned int i = 0; i < m_numButtonPairs; ++i)
	{
		if ((state.rgbButtons[i] & 0x80) != 0)
		{
			buttons |= (1 << i);
		}
	}
	if (m_present != 0 && LOWORD(state.rgdwPOV[0]) != 0xFFFF)
	{
		const DWORD pov = state.rgdwPOV[0];
		buttons |= (pov >= 31500 || pov <= 4500) ? m_hatUp : 0;
		buttons |= (pov >= 4500 && pov <= 13500) ? m_hatRight : 0;
		buttons |= (pov >= 13500 && pov <= 22500) ? m_hatDown : 0;
		buttons |= (pov >= 22500 && pov <= 31500) ? m_hatLeft : 0;
	}
	analogs[0] = static_cast<float>(state.lX) / 65535.0f;
	analogs[1] = static_cast<float>(state.lY) / 65535.0f;
	analogs[2] = static_cast<float>(state.lRx) / 65535.0f;
	analogs[3] = static_cast<float>(state.lRy) / 65535.0f;
	analogs[4] = static_cast<float>(state.lZ) / 65535.0f;
	analogs[5] = static_cast<float>(state.lRz) / 65535.0f;
	analogs[6] = (buttons & 1) != 0 ? 1.0f : 0.0f;
	analogs[7] = (buttons & 4) != 0 ? 1.0f : 0.0f;
	analogs[8] = (buttons & 8) != 0 ? 1.0f : 0.0f;
	analogs[9] = (buttons & 2) != 0 ? 1.0f : 0.0f;
	SlGamepad::UpdateState(buttons, analogs);
}

void SlGamepad_Platform::ResetStates()
{
	memset(&m_joyState, 0, sizeof(DIJOYSTATE2));
	SlGamepad::ResetStates();
}

SlGamepad_Platform::SlGamepad_Platform()
{
	m_pDevice = 0;
	memset(&m_joyState, 0, sizeof(DIJOYSTATE2));
}

const char* SlGamepad_Platform::GetClassName() const
{
	return "SlGamepad_Platform";
}

void SlGamepad_Platform::Update()
{
	memset(&m_joyState, 0, sizeof(DIJOYSTATE2));
	if (m_enabled != 0 && g_SlInput_xinputAvailable != 0)
	{
		const unsigned int was = m_present;
		m_pDevice->Poll();
		const HRESULT read = m_pDevice->GetDeviceState(sizeof(DIJOYSTATE2), &m_joyState);
		m_present = read >= 0;
		if (read < 0)
		{
			if (was != 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Lost, g_SlGamepad_Platform_lostEvent);
			}
			const HRESULT acquired = m_pDevice->Acquire();
			m_present = acquired >= 0;
			if (acquired >= 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Acquired, g_SlGamepad_Platform_acquiredEvent);
			}
		}
	}
	ProcessState();
	SlGamepad::Update();
}

// the device created for an enumerated instance (shared or exclusive, foreground or background
// as set), the joystick data format; the name, product and instance GUIDs kept
int SlGamepad_Platform::Init(const void* instanceIn)
{
	const DIDEVICEINSTANCEA* const instance = static_cast<const DIDEVICEINSTANCEA*>(instanceIn);
	DWORD cooperation = g_SlGamepad_Platform_exclusive != 0 ? DISCL_EXCLUSIVE : DISCL_NONEXCLUSIVE;
	cooperation |= g_SlGamepad_Platform_foreground == 0 ? DISCL_BACKGROUND : DISCL_FOREGROUND;
	HRESULT result = g_SlInput_Platform_directInput->CreateDevice(instance->guidInstance, &m_pDevice, 0);
	if (result < 0 || m_pDevice == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlGamepad_Platform.cpp", 0xC0);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to create device interface for %s, DInput ErrorCode:%x\n", m_name, result);
	}
	else if ((result = m_pDevice->SetCooperativeLevel(g_SlInput_Platform_window, cooperation)) < 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlGamepad_Platform.cpp", 0xC7);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to set cooperative level for %s, DInput ErrorCode:%x\n", m_name, result);
	}
	else if ((result = m_pDevice->SetDataFormat(&c_dfDIJoystick2)) < 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlGamepad_Platform.cpp", 0xCE);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to set data format for %s, DInput ErrorCode:%x\n", m_name, result);
	}
	else
	{
		m_present = 0;
		m_name = instance->tszProductName;
		m_productGuid = instance->guidProduct;
		m_instanceGuid = instance->guidInstance;
		Add();
		return 1;
	}
	return 0;
}

void SlGamepad_Platform::SetDefaultRemapTable()
{
	const int isXbox = SlStringT<char>("SlGamepadXbox_Platform") == GetClassName();
	if (isXbox != 0)
	{
		SetChannelMappings(0xE, g_SlGamepad_Platform_XboxButtonPairs, 8, g_SlGamepad_Platform_XboxAnalogPairs);
		SetButtonMappings(8, g_SlGamepad_Platform_XboxAnalogMappings);
	}
	else
	{
		SetChannelMappings(0xE, g_SlGamepad_Platform_ButtonPairs, 8, g_SlGamepad_Platform_AnalogPairs);
		SetButtonMappings(8, g_SlGamepad_Platform_AnalogMappings);
	}
	m_hatUp = 0x400;
	m_hatRight = 0x800;
	m_hatDown = 0x1000;
	m_hatLeft = 0x2000;
	const SlStringT<char>& name = m_name;
	const GUID& product = m_productGuid;
	if (name == "XBOX 360 For Windows (Controller)")
	{
		SetChannelMappings(0xE, g_SlGamepad_Platform_ButtonPairs, 0xA, g_SlGamepad_Platform_X360AnalogPairs);
		SetButtonMappings(0xA, g_SlGamepad_Platform_X360AnalogMappings);
	}
	else if (name == "Controller (XBOX 360 For Windows)")
	{
		SetChannelMappings(0xE, g_SlGamepad_Platform_ButtonPairs, 0xA, g_SlGamepad_Platform_X360AnalogPairs);
		SetButtonMappings(0xA, g_SlGamepad_Platform_X360bAnalogMappings);
	}
	else if (name == "4 axis 16 button joystick" && IsEqualGUID(product, g_SlGamepad_Platform_JoystickProduct))
	{
		SetChannelMappings(0xE, g_SlGamepad_Platform_JoystickButtonPairs, 4, g_SlGamepad_Platform_JoystickAnalogPairs);
		SetButtonMappings(4, g_SlGamepad_Platform_JoystickAnalogMappings);
	}
	else if (name == "Model Number PCL-GP100" && IsEqualGUID(product, g_SlGamepad_Platform_PCLGP100Product))
	{
		SetChannelMappings(0x10, g_SlGamepad_Platform_PCLButtonPairs, 8, g_SlGamepad_Platform_PCLAnalogPairs);
		SetButtonMappings(8, g_SlGamepad_Platform_PCLAnalogMappings);
		m_hatUp = 0x1000;
		m_hatRight = 0x2000;
		m_hatDown = 0x4000;
		m_hatLeft = 0x8000;
	}
	else
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlGamepad_Platform.cpp", 0x251);
		SlDebugPrintf(SlDebugLevel_Error, "Could not identify device '%s', loaded default remap table concider adding this device with and explicit remap table, using generic table for now....\n", m_name);
		return;
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlGamepad_Platform.cpp", 0x24F);
	SlDebugPrintf(SlDebugLevel_Info, "Loaded best guess remap table for '%s' device\n", m_name);
}
