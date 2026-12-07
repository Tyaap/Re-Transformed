#pragma once
// Hand-written: what a keyboard keeps for one input channel (SlInputDevice +0x57C points at
// m_numChannels of them, 0x104C bytes each): whether any key is down, was pressed or released;
// per key the down flag now and before and the presses and releases; the codes of the keys
// pressed and down this update. Known from SlKeyboard (Update, ResetState)
// and SlKeyboard_Platform::ProcessKeys.
// Guessed: the names, the two vectors only ever cleared. Not verified against the running game.
#include <vector>

// the key numbers (USB HID keyboard usages; SlKeyboard::GetKeyFriendlyName names them, and calls 0x88 / 0x89 / 0x8A
// Num-lock / Caps-lock / Scroll-lock as well). Known: the keys. Guessed: the names.
enum SlKeyboardKey
{
	kSlKey_A = 0x04,
	kSlKey_B = 0x05,
	kSlKey_C = 0x06,
	kSlKey_D = 0x07,
	kSlKey_E = 0x08,
	kSlKey_F = 0x09,
	kSlKey_G = 0x0A,
	kSlKey_H = 0x0B,
	kSlKey_I = 0x0C,
	kSlKey_J = 0x0D,
	kSlKey_K = 0x0E,
	kSlKey_L = 0x0F,
	kSlKey_M = 0x10,
	kSlKey_N = 0x11,
	kSlKey_O = 0x12,
	kSlKey_P = 0x13,
	kSlKey_Q = 0x14,
	kSlKey_R = 0x15,
	kSlKey_S = 0x16,
	kSlKey_T = 0x17,
	kSlKey_U = 0x18,
	kSlKey_V = 0x19,
	kSlKey_W = 0x1A,
	kSlKey_X = 0x1B,
	kSlKey_Y = 0x1C,
	kSlKey_Z = 0x1D,
	kSlKey_1 = 0x1E,
	kSlKey_2 = 0x1F,
	kSlKey_3 = 0x20,
	kSlKey_4 = 0x21,
	kSlKey_5 = 0x22,
	kSlKey_6 = 0x23,
	kSlKey_7 = 0x24,
	kSlKey_8 = 0x25,
	kSlKey_9 = 0x26,
	kSlKey_0 = 0x27,
	kSlKey_Return = 0x28,
	kSlKey_Escape = 0x29,
	kSlKey_Backspace = 0x2A,
	kSlKey_Tab = 0x2B,
	kSlKey_Space = 0x2C,
	kSlKey_Minus = 0x2D,
	kSlKey_Equals = 0x2E,
	kSlKey_LeftBracket = 0x2F,
	kSlKey_RightBracket = 0x30,
	kSlKey_Hash = 0x32,
	kSlKey_Semicolon = 0x33,
	kSlKey_Apostrophe = 0x34,
	kSlKey_Grave = 0x35,
	kSlKey_Comma = 0x36,
	kSlKey_Period = 0x37,
	kSlKey_Slash = 0x38,
	kSlKey_CapsLock = 0x39,
	kSlKey_F1 = 0x3A,
	kSlKey_F2 = 0x3B,
	kSlKey_F3 = 0x3C,
	kSlKey_F4 = 0x3D,
	kSlKey_F5 = 0x3E,
	kSlKey_F6 = 0x3F,
	kSlKey_F7 = 0x40,
	kSlKey_F8 = 0x41,
	kSlKey_F9 = 0x42,
	kSlKey_F10 = 0x43,
	kSlKey_F11 = 0x44,
	kSlKey_F12 = 0x45,
	kSlKey_PrintScreen = 0x46,
	kSlKey_ScrollLock = 0x47,
	kSlKey_Pause = 0x48,
	kSlKey_Insert = 0x49,
	kSlKey_Home = 0x4A,
	kSlKey_PageUp = 0x4B,
	kSlKey_Delete = 0x4C,
	kSlKey_End = 0x4D,
	kSlKey_PageDown = 0x4E,
	kSlKey_Right = 0x4F,
	kSlKey_Left = 0x50,
	kSlKey_Down = 0x51,
	kSlKey_Up = 0x52,
	kSlKey_NumLock = 0x53,
	kSlKey_KeypadDivide = 0x54,
	kSlKey_KeypadMultiply = 0x55,
	kSlKey_KeypadMinus = 0x56,
	kSlKey_KeypadPlus = 0x57,
	kSlKey_KeypadEnter = 0x58,
	kSlKey_Keypad1 = 0x59,
	kSlKey_Keypad2 = 0x5A,
	kSlKey_Keypad3 = 0x5B,
	kSlKey_Keypad4 = 0x5C,
	kSlKey_Keypad5 = 0x5D,
	kSlKey_Keypad6 = 0x5E,
	kSlKey_Keypad7 = 0x5F,
	kSlKey_Keypad8 = 0x60,
	kSlKey_Keypad9 = 0x61,
	kSlKey_Keypad0 = 0x62,
	kSlKey_KeypadPeriod = 0x63,
	kSlKey_Backslash = 0x64,
	kSlKey_Menu = 0x65,
	kSlKey_International2 = 0x88,
	kSlKey_International3 = 0x89,
	kSlKey_International4 = 0x8A,
	kSlKey_LeftControl = 0xE0,
	kSlKey_LeftShift = 0xE1,
	kSlKey_LeftAlt = 0xE2,
	kSlKey_LeftWindows = 0xE3,
	kSlKey_RightControl = 0xE4,
	kSlKey_RightShift = 0xE5,
	kSlKey_RightAlt = 0xE6,
	kSlKey_RightWindows = 0xE7
};

struct SlKeyboardRecord
{
	unsigned int m_anyDown;                         // +0x0
	unsigned int m_anyPressed;                      // +0x4
	unsigned int m_anyReleased;                     // +0x8
	unsigned int m_down[0x100];                     // +0xC
	unsigned int m_last[0x100];                     // +0x40C
	unsigned int m_pressed[0x100];                  // +0x80C
	unsigned int m_released[0x100];                 // +0xC0C
	std::vector<unsigned char> m_pressedKeys;       // +0x100C
	std::vector<unsigned char> m_heldKeys;          // +0x101C
	std::vector<unsigned char> m_downKeys;          // +0x102C
	std::vector<unsigned char> m_releasedKeys;       // +0x103C
};
