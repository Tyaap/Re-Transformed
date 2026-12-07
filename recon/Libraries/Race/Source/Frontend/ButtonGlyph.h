#pragma once

// Hand-written: one row of the button bar's button mapping tables (0x0C bytes; a row with a zero first
// byte ends a table). GetButtonMappingTable picks the table of a pad kind: touch, Xbox 360 pad,
// keyboard, touch-tilt.
struct ButtonGlyph
{
	union
	{
		unsigned int m_glyph;   // the text code: its key letter, then a UTF-8 private-use character
		struct
		{
			char m_letter;              // its first byte
			unsigned char m_utf8[3];    // the rest: the glyph's UTF-8 character (none when 0)
		};
	};
	unsigned int m_texture;     // Hash of the button's texture ("UI_Button_360_A.tga")
	unsigned int m_buttonMask;  // the pad button bit
};
