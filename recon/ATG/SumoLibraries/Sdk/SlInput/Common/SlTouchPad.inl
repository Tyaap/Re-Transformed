#pragma once
// Hand-written. The touch pad's event list getters: header functions (the PC keeps one copy each with
// a first user: GetEndedRange 0x0065BAF0, GetMovedRange 0x0075A8A0, GetDragRange 0x00618900).
#include "SlTouchPad.h"

namespace
{
	// the four event lists (SlTouchPad +0x86 counts, +0x8A ids)
	enum EventList
	{
		kList_Began = 0,
		kList_Ended = 1,
		kList_Moved = 2,
		kList_Active = 3
	};
}

inline int SlTouchPad::GetEndedRange(int index) const
{
	if (index >= 0 && index < static_cast<int>(m_eventCounts[kList_Ended]))
	{
		return m_events[kList_Ended][index];
	}
	return 0;
}

inline unsigned short SlTouchPad::GetMovedRange(int index) const
{
	if (index >= 0 && index < static_cast<int>(m_eventCounts[kList_Moved]))
	{
		return m_events[kList_Moved][index];
	}
	return 0;
}

inline int SlTouchPad::GetDragRange(int index) const
{
	if (index >= 0 && index < static_cast<int>(m_eventCounts[kList_Active]))
	{
		return m_events[kList_Active][index];
	}
	return 0;
}
