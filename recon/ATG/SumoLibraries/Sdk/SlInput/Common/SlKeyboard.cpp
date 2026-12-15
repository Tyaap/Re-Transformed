#include "SlInput.h"
#include "SlInputDevice.h"
#include "SlKeyboard.h"
#include "SlInputDevices.h"
#include "SlKeyboardRecord.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <string.h>
#include <vector>

// the base keyboard's Open and Close do nothing.
void SlKeyboard::Open()
{
}

void SlKeyboard::Close()
{
}

unsigned int SlKeyboard::GetKeyPressed(unsigned int channel, unsigned int key) const
{
	return m_pKeyboardRecords[GetCleanedFocusChannelRead(channel)].m_pressed[key];
}

// a key down now and before
unsigned int SlKeyboard::GetKeyHeld(unsigned int channel, unsigned int key) const
{
	return m_pKeyboardRecords[GetCleanedFocusChannelRead(channel)].m_last[key] != 0 && m_pKeyboardRecords[GetCleanedFocusChannelRead(channel)].m_down[key] != 0;
}

SlStringT<char> SlKeyboard::GetDeviceFriendlyName() const
{
	return SlStringT<char>("Keyboard");
}

// the name of a key (the engine's key numbers are USB HID usages)
SlStringT<char> SlKeyboard::GetKeyFriendlyName(unsigned int key) const
{
	switch (key)
	{
	case kSlKey_A:
		return SlStringT<char>("A");
	case kSlKey_B:
		return SlStringT<char>("B");
	case kSlKey_C:
		return SlStringT<char>("C");
	case kSlKey_D:
		return SlStringT<char>("D");
	case kSlKey_E:
		return SlStringT<char>("E");
	case kSlKey_F:
		return SlStringT<char>("F");
	case kSlKey_G:
		return SlStringT<char>("G");
	case kSlKey_H:
		return SlStringT<char>("H");
	case kSlKey_I:
		return SlStringT<char>("I");
	case kSlKey_J:
		return SlStringT<char>("J");
	case kSlKey_K:
		return SlStringT<char>("K");
	case kSlKey_L:
		return SlStringT<char>("L");
	case kSlKey_M:
		return SlStringT<char>("M");
	case kSlKey_N:
		return SlStringT<char>("N");
	case kSlKey_O:
		return SlStringT<char>("O");
	case kSlKey_P:
		return SlStringT<char>("P");
	case kSlKey_Q:
		return SlStringT<char>("Q");
	case kSlKey_R:
		return SlStringT<char>("R");
	case kSlKey_S:
		return SlStringT<char>("S");
	case kSlKey_T:
		return SlStringT<char>("T");
	case kSlKey_U:
		return SlStringT<char>("U");
	case kSlKey_V:
		return SlStringT<char>("V");
	case kSlKey_W:
		return SlStringT<char>("W");
	case kSlKey_X:
		return SlStringT<char>("X");
	case kSlKey_Y:
		return SlStringT<char>("Y");
	case kSlKey_Z:
		return SlStringT<char>("Z");
	case kSlKey_1:
	case kSlKey_Keypad1:
		return SlStringT<char>("1");
	case kSlKey_2:
	case kSlKey_Keypad2:
		return SlStringT<char>("2");
	case kSlKey_3:
	case kSlKey_Keypad3:
		return SlStringT<char>("3");
	case kSlKey_4:
	case kSlKey_Keypad4:
		return SlStringT<char>("4");
	case kSlKey_5:
	case kSlKey_Keypad5:
		return SlStringT<char>("5");
	case kSlKey_6:
	case kSlKey_Keypad6:
		return SlStringT<char>("6");
	case kSlKey_7:
	case kSlKey_Keypad7:
		return SlStringT<char>("7");
	case kSlKey_8:
	case kSlKey_Keypad8:
		return SlStringT<char>("8");
	case kSlKey_9:
	case kSlKey_Keypad9:
		return SlStringT<char>("9");
	case kSlKey_0:
	case kSlKey_Keypad0:
		return SlStringT<char>("0");
	case kSlKey_Return:
		return SlStringT<char>("Return");
	case kSlKey_Escape:
		return SlStringT<char>("Escape");
	case kSlKey_Backspace:
		return SlStringT<char>("Backspace");
	case kSlKey_Tab:
		return SlStringT<char>("Tab");
	case kSlKey_Space:
		return SlStringT<char>("Space");
	case kSlKey_Minus:
	case kSlKey_KeypadMinus:
		return SlStringT<char>("-");
	case kSlKey_Equals:
		return SlStringT<char>("=");
	case kSlKey_LeftBracket:
		return SlStringT<char>("[");
	case kSlKey_RightBracket:
		return SlStringT<char>("]");
	case kSlKey_Hash:
		return SlStringT<char>("#");
	case kSlKey_Semicolon:
		return SlStringT<char>(";");
	case kSlKey_Apostrophe:
		return SlStringT<char>("'");
	case kSlKey_Grave:
		return SlStringT<char>("`");
	case kSlKey_Comma:
		return SlStringT<char>(",");
	case kSlKey_Period:
		return SlStringT<char>(".");
	case kSlKey_Slash:
		return SlStringT<char>("//");
	case kSlKey_CapsLock:
	case kSlKey_International3:
		return SlStringT<char>("Caps-lock");
	case kSlKey_F1:
		return SlStringT<char>("F1");
	case kSlKey_F2:
		return SlStringT<char>("F2");
	case kSlKey_F3:
		return SlStringT<char>("F3");
	case kSlKey_F4:
		return SlStringT<char>("F4");
	case kSlKey_F5:
		return SlStringT<char>("F5");
	case kSlKey_F6:
		return SlStringT<char>("F6");
	case kSlKey_F7:
		return SlStringT<char>("F7");
	case kSlKey_F8:
		return SlStringT<char>("F8");
	case kSlKey_F9:
		return SlStringT<char>("F9");
	case kSlKey_F10:
		return SlStringT<char>("F10");
	case kSlKey_F11:
		return SlStringT<char>("F11");
	case kSlKey_F12:
		return SlStringT<char>("F12");
	case kSlKey_PrintScreen:
		return SlStringT<char>("Print Screen");
	case kSlKey_ScrollLock:
	case kSlKey_International4:
		return SlStringT<char>("Scroll-lock");
	case kSlKey_Pause:
		return SlStringT<char>("Pause");
	case kSlKey_Insert:
		return SlStringT<char>("Insert");
	case kSlKey_Home:
		return SlStringT<char>("Home");
	case kSlKey_PageUp:
		return SlStringT<char>("Page Up");
	case kSlKey_Delete:
		return SlStringT<char>("Delete");
	case kSlKey_End:
		return SlStringT<char>("End");
	case kSlKey_PageDown:
		return SlStringT<char>("Page Down");
	case kSlKey_Right:
		return SlStringT<char>("Right");
	case kSlKey_Left:
		return SlStringT<char>("Left");
	case kSlKey_Down:
		return SlStringT<char>("Down");
	case kSlKey_Up:
		return SlStringT<char>("Up");
	case kSlKey_NumLock:
	case kSlKey_International2:
		return SlStringT<char>("Num-lock");
	case kSlKey_KeypadDivide:
		return SlStringT<char>("/");
	case kSlKey_KeypadMultiply:
		return SlStringT<char>("*");
	case kSlKey_KeypadPlus:
		return SlStringT<char>("+");
	case kSlKey_KeypadEnter:
		return SlStringT<char>("Enter");
	case kSlKey_KeypadPeriod:
		return SlStringT<char>("NDOT");
	case kSlKey_Backslash:
		return SlStringT<char>("BSLSH");
	case kSlKey_Menu:
		return SlStringT<char>("MENU");
	case kSlKey_LeftControl:
		return SlStringT<char>("LCTRL");
	case kSlKey_LeftShift:
		return SlStringT<char>("LSHIFT");
	case kSlKey_LeftAlt:
		return SlStringT<char>("LALT");
	case kSlKey_LeftWindows:
		return SlStringT<char>("LWIN");
	case kSlKey_RightControl:
		return SlStringT<char>("RCTRL");
	case kSlKey_RightShift:
		return SlStringT<char>("RSHIFT");
	case kSlKey_RightAlt:
		return SlStringT<char>("RALT");
	case kSlKey_RightWindows:
		return SlStringT<char>("RWIN");
	default:
		return SlStringT<char>("INVALID");
	}
}

void SlKeyboard::Remove(bool all)
{
	SlInputDeviceVector& keyboards = *g_pKeyboardDevices;
	for (SlInputDeviceVector::iterator it = keyboards.begin(); it != keyboards.end(); ++it)
	{
		if (*it == this)
		{
			keyboards.erase(it);
			break;
		}
	}
	if (all)
	{
		SlInputDevice::Remove(all);
	}
}

SlKeyboard::~SlKeyboard()
{
	delete[] m_pKeyboardRecords;
}

const char* SlKeyboard::GetClassName() const
{
	return "SlKeyboard";
}

void SlKeyboard::Add()
{
	m_typeIndex = static_cast<unsigned int>(g_pKeyboardDevices->size());
	g_pKeyboardDevices->push_back(this);
	SlInputDevice::Add();
}

// the focus channel's pressed, released and down keys from its down and last tables
void SlKeyboard::Update()
{
	SlKeyboardRecord& record = m_pKeyboardRecords[GetCleanedFocusChannel(m_focusChannel)];
	record.m_anyDown = 0;
	record.m_anyPressed = 0;
	record.m_anyReleased = 0;
	record.m_pressedKeys.clear();
	record.m_downKeys.clear();
	for (unsigned int key = 0; key < 256; ++key)
	{
		record.m_anyDown |= record.m_down[key];
		const unsigned int changed = record.m_last[key] ^ record.m_down[key];
		record.m_released[key] = changed & record.m_last[key];
		record.m_pressed[key] = changed & record.m_down[key];
		m_pressedSinceFocus[key] |= record.m_pressed[key];
		record.m_released[key] &= m_pressedSinceFocus[key];
		if (record.m_pressed[key] != 0)
		{
			record.m_pressedKeys.push_back(static_cast<unsigned char>(key));
		}
		if (record.m_down[key] != 0)
		{
			record.m_downKeys.push_back(static_cast<unsigned char>(key));
		}
		record.m_anyPressed |= record.m_pressed[key];
		record.m_anyReleased |= record.m_released[key];
	}
}

void SlKeyboard::ResetState(unsigned int channel)
{
	SlKeyboardRecord& record = m_pKeyboardRecords[GetCleanedFocusChannel(channel)];
	record.m_downKeys.clear();
	record.m_releasedKeys.clear();
	record.m_pressedKeys.clear();
	record.m_heldKeys.clear();
	record.m_anyDown = 0;
	record.m_anyPressed = 0;
	record.m_anyReleased = 0;
	memset(record.m_down, 0, sizeof(record.m_down));
	memset(record.m_last, 0, sizeof(record.m_last));
	memset(record.m_pressed, 0, sizeof(record.m_pressed));
	memset(record.m_released, 0, sizeof(record.m_released));
}

// the keys held carried to the new channel; their releases do not count there until pressed
void SlKeyboard::SetFocusChannel(unsigned int channel)
{
	const SlKeyboardRecord& from = m_pKeyboardRecords[GetCleanedFocusChannelRead(m_focusChannel)];
	SlKeyboardRecord& to = m_pKeyboardRecords[GetCleanedFocusChannel(channel)];
	memcpy(to.m_down, from.m_down, sizeof(to.m_down));
	for (unsigned int key = 0; key < 256; ++key)
	{
		m_pressedSinceFocus[key] = from.m_down[key] == 0;
	}
	// not in the original: the input's views (SlInput.h) dropped when the focus moves (as SlGamepad::SetFocusChannel)
	if (GetCleanedFocusChannel(channel) != GetCleanedFocusChannel(m_focusChannel))
	{
		SlInput_ViewReset(this);
	}
	ResetState(m_focusChannel);
	m_focusChannel = channel;
}

void SlKeyboard::ResetStates()
{
	SlInput_ViewReset(this);  // not in the original: the input's views (SlInput.h)
	for (unsigned int channel = 0; channel < m_numChannels; ++channel)
	{
		ResetState(channel);
	}
	SlInputDevice::ResetStates();
}

SlKeyboard::SlKeyboard()
{
	m_pKeyboardRecords = new SlKeyboardRecord[m_numChannels];
	ResetStates();
}
