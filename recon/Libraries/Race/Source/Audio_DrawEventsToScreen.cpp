// The audio debug overlay: a list of recent sound events (an Se_TDataArray of
// DrawEventsOnScreenEvent, each with a life counter). Each update the oldest quarter of the list ages by
// one; an entry whose life runs out is removed (the later entries move up).
#include "DrawEventsOnScreen.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <string.h>
#include <new>

// The list itself: an Se_TDataArray of entries (see Se_TDataArray.h and DrawEventsOnScreenEvent.h).
// An entry's screen slot is the running event number modulo the slot count. The list's
// screen position is m_position; it starts with 32 slots and a life of 30 updates.
void DrawEventsOnScreen::Update()
{
	for (unsigned int i = 0; i < m_events.m_count; )
	{
		DrawEventsOnScreenEvent* const entry = m_events.GetItemPtr(i);
		if (entry == 0)
		{
			++i;
			continue;
		}
		if (static_cast<float>(i) / static_cast<float>(m_events.m_count) < 0.25)
		{
			--entry->m_life;
		}
		if (entry->m_life < 0 && i < m_events.m_count)
		{
			for (unsigned int j = i; j + 1 < m_events.m_count; ++j)  // (one further in the original, past the last)
			{
				memcpy(&m_events.m_pData[j], &m_events.m_pData[j + 1], sizeof(DrawEventsOnScreenEvent));
			}
			--m_events.m_count;
			continue;  // (the original skipped the entry that moved here)
		}
		++i;
	}
}

DrawEventsOnScreen::DrawEventsOnScreen(float x, float y, float z)
{
	m_position[0] = x;
	m_position[1] = y;
	m_position[2] = z;
	m_events.DestroyAll();
	m_slots = 32;
	m_life = 30;
}

DrawEventsOnScreen::~DrawEventsOnScreen()
{
}

void DrawEventsOnScreen::Add(const SlStringT<char>& text)
{
	static int id = 0;  // 0x00C4E7EC
	DrawEventsOnScreenEvent entry;
	SlStringT<char>::IntDeleteAll(entry.m_text);
	entry.m_text = text;
	entry.m_life = static_cast<int>(m_life);
	entry.m_slot = id % m_slots;
	m_events.Add(entry);
	++id;
}
