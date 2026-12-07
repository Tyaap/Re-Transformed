#pragma once
// Hand-written. One channel record of a game pad style input device (0x19C bytes, an array of
// SlInputDevice::m_numChannels, allocated by SlGamePad); a keyboard's channel records are laid out differently
// (0x413 words), so the device keeps both views. The button words are bit masks of the pad buttons. Guessed: the
// field meanings from their uses in the menus (held / pressed / released, the sticks); not verified against the
// running game.
// The bits of the button words (m_rawButtons .. m_repeating) once mapped to the pad layout. Guessed type name (the
// Wii U passes buttons as unsigned int: GetButtonFriendlyName__9SlGamepadCFUi); the enumerator names are the texts of
// g_SlGamepadXbox_ButtonNames, indexed by bit number; the XInput pair table (g_SlGamepadXbox_ButtonPairs) maps the
// shoulders to the "Trigger" bits.
enum SlGamepadButton
{
	SlGamepadButton_DPadUp = 0x1,          // "DPad Up"
	SlGamepadButton_DPadDown = 0x2,        // "DPad Down"
	SlGamepadButton_DPadLeft = 0x4,        // "DPad Left"
	SlGamepadButton_DPadRight = 0x8,       // "DPad Right"
	SlGamepadButton_A = 0x10,              // "A"
	SlGamepadButton_X = 0x20,              // "X"
	SlGamepadButton_Y = 0x40,              // "Y"
	SlGamepadButton_B = 0x80,              // "B"
	SlGamepadButton_LeftThumb = 0x100,     // "Left Thumb"
	SlGamepadButton_RightThumb = 0x200,    // "Right Thumb"
	SlGamepadButton_Start = 0x400,         // "Start"
	SlGamepadButton_Back = 0x800,          // "Back"
	SlGamepadButton_LeftTrigger = 0x1000,  // "Left Trigger"
	SlGamepadButton_Unknown13 = 0x2000,    // "Unknown"
	SlGamepadButton_RightTrigger = 0x4000, // "Right Trigger"
	SlGamepadButton_Unknown15 = 0x8000     // "Unknown"
};

struct SlPadChannelState
{
	unsigned int m_rawButtons;                          // +0x000 the platform's button bits this frame
	unsigned int m_held;                                // +0x004 buttons down
	unsigned int m_pressed;                             // +0x008 buttons gone down this frame
	unsigned int m_released;                            // +0x00C buttons gone up this frame
	unsigned int m_repeating;                           // +0x010 buttons down this frame and the last
	float m_rawAnalogs[32];                             // +0x014 the platform's analog values
	union
	{
		float m_analogs[32];                            // +0x094 the shaped analog channels
		struct
		{
			float m_stickX;                             // +0x094
			float m_stickY;                             // +0x098
		};
	};
	float m_previousAnalogs[32];                        // +0x114 the analog channels last frame
	unsigned int m_anyAnalog;                           // +0x194 an analog channel is not 0
	unsigned int m_analogChanged;                       // +0x198 an analog channel changed
};
