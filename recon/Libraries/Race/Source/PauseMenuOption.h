#pragma once
// One row of a pause menu (0x38 bytes; PauseMenu holds ten from +0x50 and an
// eleventh, the "no option" record returned past the end). PauseMenu::AddOption (both copies) fill
// one; the menu numbers the visible rows into m_row when it opens.
#include "PauseMenuCallback.h"

class PauseMenu;

// Guessed: the names (behaviour; Three after cVerticalMenuHelper::SetThreeOptionValue). The kind of a pause menu option, in m_type.
enum PauseMenuOptionType
{
	PauseMenuOptionType_Action = 0,
	PauseMenuOptionType_Toggle = 1,
	PauseMenuOptionType_OnOff = 2,
	PauseMenuOptionType_Three = 3,
	PauseMenuOptionType_Slider = 4,
	PauseMenuOptionType_SubMenu = 5,
};

struct PauseMenuOption
{
	// m_value as one word: a type 3 option's choice and count; GetValue keeps 20 bits. Guessed: the names.
	enum
	{
		kThree_CountShift = 16,
		kThree_ValueMask = 0xFFFFF
	};

	PauseMenuCallback m_callback; // +0x00 run on the handler with &value (null for a sub menu)
	unsigned int m_hash; // +0x10 the option's name (its row text)
	PauseMenuOptionType m_type; // +0x14
	int m_visible; // +0x18
	unsigned int m_row; // +0x1C the menu row (touch object); 0xFF hidden
	unsigned int m_text; // +0x20 the button bar's header text
	int m_needsConfirm; // +0x24 a yes / no pop-up first
	unsigned int m_confirmText; // +0x28 its question
	const unsigned int* m_pChoiceTexts; // +0x2C the choices' texts (type 3)
	unsigned int m_numChoices; // +0x30
	union  // +0x34
	{
		unsigned int m_value;           // a toggle's or slider's value
		PauseMenu* m_pSubMenu;        // type 5
		struct
		{
			short m_choice;             // type 3: the choice ..
			unsigned short m_choiceCount; // .. of this many
		};
	};
};
