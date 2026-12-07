// The DirectInput keyboard (SlKeyboard_Platform, 0xA84 bytes, with the functions deleting destructor, Add /
// Remove, Open, Update, Close, ResetStates, GetClassName, SetFocusChannel, GetKeyPressed, GetKeyHeld,
// GetDeviceFriendlyName, GetKeyFriendlyName) reads its device into 256 key bytes each update; a lost device
// sends "lost" (3), is acquired again and sends "acquired" (4). The keys then go into the focus channel's
// record (0x104C bytes: the keys down, the last ones, the pressed ones) through the table from DirectInput key
// codes to the engine's keys (made from the pairs). The constructor also makes, from the current keyboard
// layout, each scan code's key and its characters plain, shifted and with control (four bytes a code) and
// each key's scan code.
#define DIRECTINPUT_VERSION 0x0800
#include "SlMemory/Common/SlMemory.h"
#include "SlInput.h"
#include "SlInputDevice.h"
#include "SlKeyboard.h"
#include "SlKeyboard_Platform.h"
#include "SlCore/Common/SlStringT.h"
#include <dinput.h>
#include <new>
#include <string.h>
#include <windows.h>
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlString.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlGamepadXbox_Platform.h"

extern IDirectInput8A* g_SlInput_Platform_directInput;                      // 0x00BC5E90
extern HWND g_SlInput_Platform_window;                                      // 0x00B14838
int g_SlKeyboard_Platform_exclusive;                                         // 0x00BC6040
int g_SlKeyboard_Platform_noWindowsKey;                                      // 0x00BC6044
int g_SlKeyboard_Platform_foreground = 1;                             // 0x00B14C78
int g_SlKeyboard_Platform_codeKeyPairCount = 106;                    // 0x00B14C7C
unsigned char g_SlKeyboard_Platform_codeKeyPairs[0x6A][2] = { 1, 41, 2, 30, 3, 31, 4, 32, 5, 33, 6, 34, 7, 35, 8, 36, 9, 37, 10, 38, 11, 39, 12, 45, 13, 46, 14, 42, 15, 43, 16, 20, 17, 26, 18, 8, 19, 21, 20, 23, 21, 28, 22, 24, 23, 12, 24, 18, 25, 19, 26, 47, 27, 48, 28, 40, 29, 224, 30, 4, 31, 22, 32, 7, 33, 9, 34, 10, 35, 11, 36, 13, 37, 14, 38, 15, 39, 51, 40, 52, 41, 53, 42, 225, 43, 50, 86, 100, 44, 29, 45, 27, 46, 6, 47, 25, 48, 5, 49, 17, 50, 16, 51, 54, 52, 55, 53, 56, 54, 229, 55, 85, 56, 226, 57, 44, 58, 57, 59, 58, 60, 59, 61, 60, 62, 61, 63, 62, 64, 63, 65, 64, 66, 65, 67, 66, 68, 67, 69, 83, 70, 71, 71, 95, 72, 96, 73, 97, 74, 86, 75, 92, 76, 93, 77, 94, 78, 87, 79, 89, 80, 90, 81, 91, 82, 98, 83, 99, 87, 68, 88, 69, 156, 88, 157, 228, 181, 84, 184, 230, 197, 72, 199, 74, 200, 82, 201, 75, 203, 80, 205, 79, 207, 77, 208, 81, 209, 78, 210, 73, 211, 76, 219, 227, 220, 231, 221, 101, 183, 70, 255, 255 }; // 0x00B14C80 ({code, key} pairs)
SlStringT<char> g_SlKeyboard_Platform_lostEvent(" Keyboard device lost focus, attempting acquire. ");                           // 0x00BC6048
SlStringT<char> g_SlKeyboard_Platform_acquiredEvent(" Keyboard device had lost focus, focus re-acquired. ");                       // 0x00BC6068
unsigned char g_SlKeyboard_Platform_keyFromCode[0x100];              // 0x00BC5F40
unsigned char g_SlKeyboard_Platform_codeChars[0x6A][4];              // 0x00BC6218
unsigned char g_SlKeyboard_Platform_codeOfKey[0x100];                // 0x00BC6118

SlKeyboard_Platform::SlKeyboard_Platform()
{
	m_pDevice = 0;
	memset(g_SlKeyboard_Platform_keyFromCode, 0xFF, sizeof(g_SlKeyboard_Platform_keyFromCode));
	for (int i = 0; i < 0x6A; ++i)
	{
		g_SlKeyboard_Platform_keyFromCode[g_SlKeyboard_Platform_codeKeyPairs[i][0]] = g_SlKeyboard_Platform_codeKeyPairs[i][1];
	}
	const HKL layout = GetKeyboardLayout(0);
	for (int code = 0; code < 0x6A; ++code)
	{
		const unsigned int key = g_SlKeyboard_Platform_codeKeyPairs[code][1];
		unsigned int codeOfKey = 0xFFFFFFFF;
		const UINT virtualKey = MapVirtualKeyA(code, MAPVK_VSC_TO_VK);
		if (virtualKey != 0)
		{
			g_SlKeyboard_Platform_codeChars[code][0] = static_cast<unsigned char>(key);
			codeOfKey = code;
			// the character plain, shifted and with control, through one key state
			WORD character[2] = { 0, 0 };
			BYTE keys[0x100];
			memset(keys, 0, sizeof(keys));
			g_SlKeyboard_Platform_codeChars[code][1] = ToAsciiEx(virtualKey, code, keys, character, 0, layout) != 0 ? static_cast<char>(character[0]) : '\0';
			memset(keys, 0, sizeof(keys));
			keys[VK_SHIFT] |= 0x80;
			g_SlKeyboard_Platform_codeChars[code][2] = ToAsciiEx(virtualKey, code, keys, character, 0, layout) != 0 ? static_cast<char>(character[0]) : '\0';
			memset(keys, 0, sizeof(keys));
			keys[VK_CONTROL] |= 0x80;
			g_SlKeyboard_Platform_codeChars[code][3] = ToAsciiEx(virtualKey, code, keys, character, 0, layout) != 0 ? static_cast<char>(character[0]) : '\0';
		}
		g_SlKeyboard_Platform_codeOfKey[key] = static_cast<unsigned char>(codeOfKey);
	}
}

void SlKeyboard_Platform::Open()
{
	const int result = m_pDevice->Acquire();
	if (result < 0)
	{
		SlDebugPrintfNoLevel("SlKeyboard_Platform::Open m_pDevice->Acquire Failed(%0x)", result);
	}
	m_present = result >= 0;
	SlKeyboard::Open();
}

void SlKeyboard_Platform::Close()
{
	if (m_pDevice != 0)
	{
		m_pDevice->Release();
	}
	SlKeyboard::Close();
}

void SlKeyboard_Platform::ResetStates()
{
	SlKeyboard::ResetStates();
}

const char* SlKeyboard_Platform::GetClassName() const
{
	return "SlKeyboard_Platform";
}

// the key bytes into the focus channel's record (the last keys kept)
void SlKeyboard_Platform::ProcessKeys()
{
	SlKeyboardRecord& record = m_pKeyboardRecords[SlInputDevice::GetCleanedFocusChannel(m_focusChannel)];
	memcpy(record.m_last, record.m_down, sizeof(record.m_last));
	memset(record.m_down, 0, sizeof(record.m_down));
	for (int code = 0; code < 0x100; ++code)
	{
		if ((m_keyState[code] & 0x80) != 0)
		{
			record.m_down[g_SlKeyboard_Platform_keyFromCode[code]] = 1;
		}
	}
}

// the system keyboard's device: shared or exclusive, foreground or background (without the
// Windows key when shared in the foreground and asked), the keyboard data format
int SlKeyboard_Platform::Init(const void* instanceIn)
{
	const DIDEVICEINSTANCEA* const instance = static_cast<const DIDEVICEINSTANCEA*>(instanceIn);
	DWORD cooperation = g_SlKeyboard_Platform_exclusive != 0 ? DISCL_EXCLUSIVE : DISCL_NONEXCLUSIVE;
	if (g_SlKeyboard_Platform_foreground != 0)
	{
		cooperation |= DISCL_FOREGROUND;
	}
	else
	{
		cooperation |= DISCL_BACKGROUND;
	}
	if (g_SlKeyboard_Platform_noWindowsKey != 0 && g_SlKeyboard_Platform_exclusive == 0 && g_SlKeyboard_Platform_foreground != 0)
	{
		cooperation |= DISCL_NOWINKEY;
	}
	if (g_SlInput_Platform_directInput->CreateDevice(GUID_SysKeyboard, &m_pDevice, 0) < 0 || m_pDevice == 0
		|| m_pDevice->SetDataFormat(&c_dfDIKeyboard) < 0 || m_pDevice->SetCooperativeLevel(g_SlInput_Platform_window, cooperation) < 0)
	{
		return 0;
	}
	m_name = instance->tszProductName;
	m_instanceGuid = instance->guidInstance;
	Add();
	return 1;
}

void SlKeyboard_Platform::Update()
{
	memset(m_keyState, 0, sizeof(m_keyState));
	if (m_enabled != 0 && g_SlInput_xinputAvailable != 0)
	{
		const unsigned int was = m_present;
		const HRESULT read = m_pDevice->GetDeviceState(sizeof(m_keyState), m_keyState);
		m_present = read >= 0;
		if (read < 0)
		{
			if (was != 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Lost, g_SlKeyboard_Platform_lostEvent);
			}
			const HRESULT acquired = m_pDevice->Acquire();
			m_present = acquired >= 0;
			if (acquired >= 0)
			{
				SlInput::SendEvent(*this, SlInputEvent::SlEventType_Acquired, g_SlKeyboard_Platform_acquiredEvent);
			}
		}
	}
	ProcessKeys();
	SlKeyboard::Update();
}

// A key's name: the character the current layout gives its scan code; the base class's name for
// space, backspace and keys that have no character.
SlStringT<char> SlKeyboard_Platform::GetKeyFriendlyName(unsigned int key) const
{
	SlStringT<char> name;
	unsigned char code = 0;
	for (int i = 0; i < g_SlKeyboard_Platform_codeKeyPairCount; ++i)
	{
		if (g_SlKeyboard_Platform_codeKeyPairs[i][1] == key)
		{
			code = g_SlKeyboard_Platform_codeKeyPairs[i][0];
		}
	}
	static const HKL s_layout = GetKeyboardLayout(0);
	const UINT mapScanToKey = 3;
	const UINT mapKeyToCharacter = 2;
	const UINT virtualKey = MapVirtualKeyExA(code, mapScanToKey, s_layout);
	wchar_t text[2];
	text[0] = static_cast<wchar_t>(MapVirtualKeyExA(virtualKey, mapKeyToCharacter, s_layout));
	text[1] = 0;
	if (virtualKey == 0 || text[0] == 0 || code == DIK_SPACE || code == DIK_BACK)
	{
		return SlKeyboard::GetKeyFriendlyName(key);
	}
	const SlStringT<wchar_t> wide(text);
	SlString16toSlString(wide, name);
	return name;
}
