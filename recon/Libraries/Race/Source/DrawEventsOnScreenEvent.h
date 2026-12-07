#pragma once
// DrawEventsOnScreenEvent: one line of the audio debug overlay (hand-written; the name is
// descriptive). 0x28 bytes: the text (an SlStringT), its life in
// updates (the list's m_life when added) and its screen slot (the running event number modulo the
// list's slot count).
//
// The list grows by copying: a fresh text assigned from the old one (when not the same), then the
// life and the slot. Removing a line moves the later ones up as plain bytes (rep movsd).
// Not verified against the running game.
#include "SlCore/Common/SlStringT.h"

struct DrawEventsOnScreenEvent
{
	DrawEventsOnScreenEvent()
	{
	}

	DrawEventsOnScreenEvent(const DrawEventsOnScreenEvent& other)
	{
		if (&m_text != &other.m_text)
		{
			SlStringT<char>::IntAssign(m_text, other.m_text.m_pData, other.m_text.m_uLength);
		}
		m_life = other.m_life;
		m_slot = other.m_slot;
	}

	SlStringT<char> m_text;   // +0x00
	int m_life;                 // +0x20
	unsigned int m_slot;        // +0x24
};
