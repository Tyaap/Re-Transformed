#pragma once
// Hand-written. The pieces of EntityVisibilityInfo (Libraries/Race/Source/EntityVisibilityManager.cpp):
// - a racer slot (0x2C bytes, five of them): the entity's colour as that racer sees it, one per buffer
// (the main thread writes one while the render side reads the other), the fade timer, the fade state
// and the racer;
// - the slot colour (an SlColourf<0, 1, 2, 3>; they start at SlColourStatic::WHITE), whose default
// constructor is not written here, so it is only declared;
// - a "transparency" shader constant of the entity's models (8 bytes, kept in a std::vector): its index
// in the model's constant array and its own value, which the alpha scales.
// Guessed: all names.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"

class Racer;

struct EntityVisibilityColour : public SlColourfRGBA
{
	EntityVisibilityColour();                       // out of line (the folded empty 0x004014E0)

	using SlColourfRGBA::operator=;
};

struct EntityVisibilitySlot
{
	inline EntityVisibilitySlot()
	{
		m_fadeTime = 0.0f;
		m_state = 2;
		m_colours[0] = SlColourStatic<SlColourfRGBA>::WHITE;
		m_colours[1] = SlColourStatic<SlColourfRGBA>::WHITE;
		m_pRacer = 0;
	}

	EntityVisibilityColour m_colours[2];            // +0x0
	float m_fadeTime;                               // +0x20
	int m_state;                                    // +0x24 (FadeState)
	Racer* m_pRacer;                              // +0x28
};

struct EntityVisibilityConstant
{
	unsigned int m_index;                           // +0x0
	float m_value;                                  // +0x4
};
