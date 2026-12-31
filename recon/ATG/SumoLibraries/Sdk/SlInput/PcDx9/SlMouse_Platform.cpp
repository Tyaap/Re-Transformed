#define DIRECTINPUT_VERSION 0x0800
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlMouse.h"
#include "SlInput/Common/SlMouse_Platform.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlInput/Common/SlMousePosition.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlDebug.h"
#include "SlInput/Common/SlGamepadXbox_Platform.h"
#include "SlInput_Platform.h"
#include <dinput.h>
#include <new>
#include <string.h>
#include <vector>
#include <windows.h>
#include <math.h>
#include <stdlib.h>

float g_SlInput_screenWidth = 1000.0f;  // 0x00B15450
float g_SlInput_screenHeight = 1000.0f;  // 0x00B15454
int g_SlMouse_Platform_exclusive;  // 0x00BC5EF4
int g_SlMouse_Platform_foreground = 1;  // 0x00B14B88
int g_SlMouse_Platform_clipCursor = 1;  // 0x00B14B8C the cursor is held within the window
SlInputRemap g_SlMouse_Platform_ButtonPairs[8] = { 1, 0x10, 2, 0x20, 4, 0x40, 8, 0x80, 0x10, 0x100, 0x20, 0x200, 0x40, 0x400, 0x80, 0x800 }; // 0x00B14B90
SlInputRemap g_SlMouse_Platform_AnalogPairs[7] = { 0, 0, 1, 1, 2, 25, 3, 26, 4, 27, 6, 10, 7, 11 }; // 0x00B14BD0
SlInputAnalogConfig g_SlMouse_Platform_AnalogConfigs[7] =
{
	0, SlInputAnalogConfig::kShape_Round, 0.01f, 1,
	1, SlInputAnalogConfig::kShape_RoundNegate, 0.01f, 0,
	0x19, SlInputAnalogConfig::kShape_Direct, 0.0f, 0xFFFFFFFF,
	0x1A, SlInputAnalogConfig::kShape_Direct, 0.0f, 0xFFFFFFFF,
	0x1B, SlInputAnalogConfig::kShape_Direct, 0.0f, 0xFFFFFFFF,
	0xA, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
	0xB, SlInputAnalogConfig::kShape_Direct, 0.0f, 0,
}; // 0x00B14C08
int g_SlMouse_Platform_clipToWindow;  // 0x00BC5EF8
SlStringT<char> g_SlMouse_Platform_lostEvent(" Mouse device lost focus, attempting acquire. ");  // 0x00BC5EFC
SlStringT<char> g_SlMouse_Platform_acquiredEvent(" Mouse device had lost focus, focus re-acquired. ");  // 0x00BC5F1C

// the DirectInput mouse
SlMouse_Platform::SlMouse_Platform()
{
	m_pDevice = 0;
}

SlMouse_Platform::~SlMouse_Platform()
{
	for (int i = 0; i < static_cast<int>(m_touchConnected); ++i)
	{
		SlTouchPad* const pad = m_pTouchPads[i];
		if (pad != 0)
		{
			delete pad;
		}
	}
}

void SlMouse_Platform::Close()
{
	if (m_pDevice != 0)
	{
		m_pDevice->Release();
	}
	m_pDevice = 0;
	SlMouse::Close();
}

void SlMouse_Platform::SetDefaultRemapTable()
{
	SlInputDevice::SetRemapTable(8, g_SlMouse_Platform_ButtonPairs, 7, g_SlMouse_Platform_AnalogPairs);
	SlInputDevice::SetAnalogConfig(7, g_SlMouse_Platform_AnalogConfigs);
}

const char* SlMouse_Platform::GetClassName() const
{
	return "SlMouse_Platform";
}

namespace
{
	// Not in the original (taken out of ProcessState, which reads it the same way): the cursor's place in the
	// window's client area as fractions, or false when it does not show
	bool SlMouse_Platform_ReadCursor(float* x, float* y)
	{
		static int s_test = -1;
		if (s_test < 0)
		{
			const char* const text = getenv("SART_TESTCURSOR");
			s_test = text != 0 && text[0] != 0 && text[0] != '0' ? 1 : 0;
		}
		if (s_test != 0)
		{
			// a test run's cursor: round a circle about the middle, three seconds a turn, by the wall clock
			LARGE_INTEGER now;
			LARGE_INTEGER frequency;
			QueryPerformanceCounter(&now);
			QueryPerformanceFrequency(&frequency);
			const double turn = fmod(static_cast<double>(now.QuadPart) / static_cast<double>(frequency.QuadPart), 3.0) / 3.0;
			*x = 0.5f + 0.3f * static_cast<float>(cos(turn * 6.283185307179586));
			*y = 0.5f + 0.3f * static_cast<float>(sin(turn * 6.283185307179586));
			return true;
		}
		CURSORINFO cursor;
		cursor.flags = 0;
		cursor.hCursor = 0;
		cursor.ptScreenPos.x = 0;
		cursor.ptScreenPos.y = 0;
		cursor.cbSize = sizeof(cursor);
		if (GetCursorInfo(&cursor) == 0 || (cursor.flags & 2) != 0)
		{
			return false;
		}
		POINT point;
		point.x = cursor.ptScreenPos.x;
		point.y = cursor.ptScreenPos.y;
		ScreenToClient(g_SlInput_Platform_window, &point);
		RECT client;
		GetClientRect(g_SlInput_Platform_window, &client);
		*x = static_cast<float>(point.x - client.left) / static_cast<float>(client.right - client.left);
		*y = static_cast<float>(point.y - client.top) / static_cast<float>(client.bottom - client.top);
		if (g_SlMouse_Platform_clipCursor != 0)
		{
			*x = *x < 0.0f ? 0.0f : (*x > 1.0f ? 1.0f : *x);
			*y = *y < 0.0f ? 0.0f : (*y > 1.0f ? 1.0f : *y);
		}
		return true;
	}
}

bool SlMouse_Platform_CursorNow(float* x, float* y)
{
	if (!SlMouse_Platform_ReadCursor(x, y))
	{
		return false;
	}
	*x *= g_SlInput_screenWidth;
	*y *= g_SlInput_screenHeight;
	return true;
}

// the device acquired and the touch pad emulation made
void SlMouse_Platform::Open()
{
	const HRESULT result = m_pDevice->Acquire();
	if (result < 0)
	{
		SlDebugPrintfNoLevel("SlMouse_Platform::Open m_pDevice->Acquire Failed(%0x)", result);
	}
	m_touchConnected = 1;
	m_present = result >= 0;
	m_pTouchPads[0] = new SlMouseTouchPad();
	SlGamepad::Open();
}

// The state read this frame becomes the gamepad's: a button mask, the cursor's place in the window
// (when it shows; kept within the window when that flag is set, and the focus channel's position
// follows it), then the three movement axes and the two main buttons.
void SlMouse_Platform::ProcessState()
{
	unsigned int buttons = 0;
	for (unsigned int i = 0; i < m_numButtonPairs; ++i)
	{
		if ((m_mouseState.rgbButtons[i] & 0x80) != 0)
		{
			buttons |= (1 << i);
		}
	}
	float axes[32];
	memset(axes, 0, sizeof(axes));
	if (m_present != 0)
	{
		if (SlMouse_Platform_ReadCursor(&axes[0], &axes[1]))
		{
			SetChannelPosition(m_focusChannel, axes[0] * g_SlInput_screenWidth, axes[1] * g_SlInput_screenHeight);
		}
		axes[2] = static_cast<float>(m_mouseState.lX);
		axes[3] = static_cast<float>(m_mouseState.lY);
		axes[4] = static_cast<float>(m_mouseState.lZ);
		axes[6] = (buttons & 1) != 0 ? 1.0f : 0.0f;
		axes[7] = (buttons & 2) != 0 ? 1.0f : 0.0f;
	}
	SetState(buttons, axes);
}

int SlMouse_Platform::Init(const void* instanceIn)
{
	const DIDEVICEINSTANCEA* const instance = static_cast<const DIDEVICEINSTANCEA*>(instanceIn);
	DWORD cooperation = g_SlMouse_Platform_exclusive != 0 ? DISCL_EXCLUSIVE : DISCL_NONEXCLUSIVE;
	if (g_SlMouse_Platform_foreground != 0)
	{
		cooperation |= DISCL_FOREGROUND;
	}
	else
	{
		cooperation |= DISCL_BACKGROUND;
	}
	HRESULT result = g_SlInput_Platform_directInput->CreateDevice(instance->guidInstance, &m_pDevice, 0);
	if (result < 0 || m_pDevice == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlMouse_Platform.cpp", 273);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to create device interface for %s, DInput ErrorCode:%x\n", m_name.AsChar(), result);
	}
	else if ((result = m_pDevice->SetCooperativeLevel(g_SlInput_Platform_window, cooperation)) < 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlMouse_Platform.cpp", 280);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to set cooperative level for %s, DInput ErrorCode:%x\n", m_name.AsChar(), result);
	}
	else if ((result = m_pDevice->SetDataFormat(&c_dfDIMouse2)) < 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlMouse_Platform.cpp", 287);
		SlDebugPrintf(SlDebugLevel_Error, "Failed to set data format for %s, DInput ErrorCode:%x\n", m_name.AsChar(), result);
	}
	else
	{
		m_present = 0;
		m_name = instance->tszProductName;
		m_instanceGuid = instance->guidInstance;
		Add();
		return 1;
	}
	return 0;
}

// a screen-space position (0 .. screen width/height) as a client-area point (inverse of ToNormalised)
void SlMouse_Platform::ToClient(float x, float y, int* clientX, int* clientY)
{
	RECT client;
	GetClientRect(g_SlInput_Platform_window, &client);
	*clientX = static_cast<int>(x / g_SlInput_screenWidth * (client.right - client.left)) + client.left;
	*clientY = static_cast<int>(y / g_SlInput_screenHeight * (client.bottom - client.top)) + client.top;
}

// a client-area point as a position over the screen size
void SlMouse_Platform::ToNormalised(int clientX, int clientY, float* x, float* y)
{
	RECT client;
	GetClientRect(g_SlInput_Platform_window, &client);
	*x = static_cast<float>(clientX - client.left) / static_cast<float>(client.right - client.left);
	*y = static_cast<float>(clientY - client.top) / static_cast<float>(client.bottom - client.top);
	*x = *x * g_SlInput_screenWidth;
	*y = g_SlInput_screenHeight * *y;
}

void SlMouse_Platform::GetPosition(unsigned int channel, float* x, float* y) const
{
	*x = m_pMousePositions[GetCleanedFocusChannelRead(channel)].m_x;
	*y = m_pMousePositions[GetCleanedFocusChannelRead(channel)].m_y;
}

void SlMouse::SetChannelPosition(unsigned int channel, float x, float y)
{
	m_pMousePositions[GetCleanedFocusChannelWrite(channel)].m_x = x;
	m_pMousePositions[GetCleanedFocusChannelWrite(channel)].m_y = y;
}

void SlMouse_Platform::Update()
{
	memset(&m_mouseState, 0, sizeof(m_mouseState));
	if (m_enabled != 0 && g_SlInput_xinputAvailable != 0)
	{
		const unsigned int was = m_present;
		m_pDevice->Poll();
		const HRESULT read = m_pDevice->GetDeviceState(sizeof(m_mouseState), &m_mouseState);
		m_present = read >= 0;
		if (read < 0)
		{
			if (was != 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Lost, g_SlMouse_Platform_lostEvent);
			}
			const HRESULT acquired = m_pDevice->Acquire();
			m_present = acquired >= 0;
			if (acquired >= 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Acquired, g_SlMouse_Platform_acquiredEvent);
			}
		}
		if (g_SlMouse_Platform_clipToWindow != 0)
		{
			GUITHREADINFO thread;
			memset(&thread, 0, sizeof(thread));
			thread.cbSize = sizeof(thread);
			GetGUIThreadInfo(GetWindowThreadProcessId(g_SlInput_Platform_window, 0), &thread);
			if (thread.hwndCapture == 0 || thread.hwndCapture != g_SlInput_Platform_window)
			{
				CURSORINFO cursor;
				cursor.flags = 0;
				cursor.hCursor = 0;
				cursor.ptScreenPos.x = 0;
				cursor.ptScreenPos.y = 0;
				cursor.cbSize = sizeof(cursor);
				if (GetCursorInfo(&cursor) && WindowFromPoint(cursor.ptScreenPos) != g_SlInput_Platform_window)
				{
					// no buttons while the cursor is over another window
					memset(m_mouseState.rgbButtons, 0, sizeof(m_mouseState.rgbButtons));
				}
			}
		}
	}
	ProcessState();
	SlGamepad::Update();
	for (int i = 0; i < static_cast<int>(m_touchConnected); ++i)
	{
		SlMouseTouchPad* const pad = static_cast<SlMouseTouchPad*>(m_pTouchPads[i]);
		const unsigned int focus = m_focusChannel;
		float x;
		float y;
		GetPosition(focus, &x, &y);
		const unsigned int read = SlInputDevice::GetCleanedFocusChannelRead(focus);
		const unsigned int held = m_pPadChannels[read].m_repeating;
		pad->m_cursorX = x;
		pad->m_cursorY = y;
		pad->m_buttonDown = (held & SlGamepadButton_A) != 0;
		pad->Update();
	}
}

// the position set on the focus channel and the cursor moved there
void SlMouse_Platform::SetPosition(float x, float y)
{
	const unsigned int focus = m_focusChannel;
	m_pMousePositions[GetCleanedFocusChannelWrite(focus)].m_x = x;
	m_pMousePositions[GetCleanedFocusChannelWrite(focus)].m_y = y;
	RECT client;
	GetClientRect(g_SlInput_Platform_window, &client);
	const int screenY = client.top + static_cast<int>(static_cast<float>(client.bottom - client.top) * (y / g_SlInput_screenHeight));
	POINT point;
	point.x = static_cast<int>(x / g_SlInput_screenWidth * static_cast<float>(client.right - client.left)) + client.left;
	point.y = screenY;
	ClientToScreen(g_SlInput_Platform_window, &point);
	SetCursorPos(point.x, screenY);
}

// the mouse base
void SlMouse::Close()
{
	ResetStates();
}

SlMouse::~SlMouse()
{
	delete[] m_pMousePositions;
}

void SlMouse::SetFocusChannel(unsigned int channel)
{
	const SlMousePosition& from = m_pMousePositions[SlInputDevice::GetCleanedFocusChannelRead(m_focusChannel)];
	SlMousePosition& to = m_pMousePositions[GetCleanedFocusChannelWrite(channel)];
	to.m_x = from.m_x;
	to.m_y = from.m_y;
	SlMousePosition& position = m_pMousePositions[GetCleanedFocusChannelWrite(m_focusChannel)];
	position.m_x = g_SlInput_screenWidth * 0.5f;
	position.m_y = g_SlInput_screenHeight * 0.5f;
	SlGamepad::SetFocusChannel(channel);
}

void SlMouse::ResetStates()
{
	for (unsigned int channel = 0; channel < m_numChannels; ++channel)
	{
		SlMousePosition& position = m_pMousePositions[GetCleanedFocusChannelWrite(channel)];
		position.m_x = g_SlInput_screenWidth * 0.5f;
		position.m_y = g_SlInput_screenHeight * 0.5f;
	}
	SlGamepad::ResetStates();
}

SlMouse::SlMouse()
{
	m_pMousePositions = new SlMousePosition[m_numChannels];
	ResetStates();
}

void SlMouse::Remove(bool all)
{
	SlInputDeviceVector& mice = *SlInput::m_Mouse;
	for (SlInputDeviceVector::iterator it = mice.begin(); it != mice.end(); ++it)
	{
		if (*it == this)
		{
			mice.erase(it);
			break;
		}
	}
	if (all)
	{
		SlInputDevice::Remove(all);
	}
}

void SlMouse::Add()
{
	SetDefaultRemapTable();
	m_typeIndex = static_cast<unsigned int>(SlInput::m_Mouse->size());
	SlInput::m_Mouse->push_back(this);
	SlInputDevice::Add();
}
