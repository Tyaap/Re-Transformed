// The tracker follows one touch of a touch pad: it picks up a touch that began (or, after a few
// lost frames, a young one still down), reports it pressed, then dragged once it is held for the
// pad's drag delay or leaves the drag range, and released when it lifts. Taps within the pad's
// double tap time are counted; a held touch repeats after the repeat delay. Each update leaves
// the frame's events in m_events (the kEvent_ bits). States: 0 none, 1 idle, 2 ended, 4 pressed,
// 5 dragging, 6 held (no drag), 7 cancelled. Ending a touch moves a pending one (state below 4) to
// ended and an active one to cancelled; disabling the tracker ends its touch.
//
// Guessed: the names of the states, events and members.
#include "SlMemory/Common/SlMemory.h"
#include "SlSingleTouchTracker.h"
#include "SlTouchPad.h"
#include "SlTouchPad.inl"
#include <math.h>
#include <windows.h>

namespace
{
	const unsigned char kTouch_Down = 0x2;
	const unsigned char kTouch_Claimed = 0x10;
}

void SlSingleTouchTracker::Reset()
{
	m_startX = 0.0f;
	m_startY = 0.0f;
	m_x = 0.0f;
	m_y = 0.0f;
	m_dragX = 0.0f;
	m_dragY = 0.0f;
	m_lastDragX = 0.0f;
	m_lastDragY = 0.0f;
	m_deltaX = 0.0f;
	m_deltaY = 0.0f;
	m_touchId = 0;
	m_lastFrame = 0;
	m_events = 0;
	m_tapTicks = 0;
	m_state = kState_Idle;
	m_tapCount = 0;
	m_suppress = 0;
}

SlSingleTouchTracker::SlSingleTouchTracker()
{
	m_startX = 0.0f;
	m_startY = 0.0f;
	m_x = 0.0f;
	m_y = 0.0f;
	m_dragX = 0.0f;
	m_dragY = 0.0f;
	m_lastDragX = 0.0f;
	m_lastDragY = 0.0f;
	m_deltaX = 0.0f;
	m_deltaY = 0.0f;
	m_touchId = 0;
	m_lastFrame = 0;
	m_events = 0;
	m_tapTicks = 0;
	m_state = kState_Idle;
	m_enabled = 1;
	m_tapCount = 0;
	m_suppress = 0;
}

void SlSingleTouchTracker::EndTouch(unsigned int update)
{
	m_state = (m_state < kState_FirstActive) ? kState_Ended : kState_Cancelled;
	if (update != 0)
	{
		Update(0);
	}
}

void SlSingleTouchTracker::SetEnabled(unsigned int enabled)
{
	const int disabling = m_enabled != 0 && enabled == 0;
	m_enabled = enabled != 0;
	if (disabling)
	{
		m_state = (m_state < kState_FirstActive) ? kState_Ended : kState_Cancelled;
	}
}

void SlSingleTouchTracker::Update(SlTouchPad* pad)
{
	unsigned short frames;
	unsigned short frame;
	if (pad == 0)
	{
		frames = 1;
		m_state = (m_state < kState_FirstActive) ? kState_Ended : kState_Cancelled;
		frame = 0;
	}
	else
	{
		frame = pad->m_frame;
		frames = (m_lastFrame == 0) ? 0 : static_cast<unsigned short>(frame - m_lastFrame);
	}
	m_lastFrame = frame;

	// the tap sequence runs out after the double tap time
	unsigned short events = 0;
	if (m_tapTicks != 0)
	{
		unsigned int interval = 0;
		if (pad != 0 && m_suppress == 0)
		{
			interval = pad->m_doubleTapTicks;
		}
		if (GetTickCount() - m_tapTicks >= interval)
		{
			if (m_tapCount == 1)
			{
				events = kEvent_SingleTap;
			}
			events |= kEvent_TapsOver;
			m_tapTicks = 0;
			m_tapCount = 0;
		}
	}

	const SlTouch* touch = 0;
	if (m_state != kState_None && m_state != kState_Idle)
	{
		if (m_state == kState_Ended || m_state == kState_Cancelled)
		{
			m_lastDragX = m_dragX;
			m_tapTicks = 0;
			m_lastDragY = m_dragY;
			m_state = kState_Idle;
			m_touchId = 0;
			m_deltaX = 0.0f;
			m_tapCount = 0;
			m_suppress = 0;
			m_deltaY = 0.0f;
			events = kEvent_Reset;
		}
		else
		{
			m_lastDragX = m_dragX;
			m_lastDragY = m_dragY;
			if (m_enabled != 0)
			{
				touch = (pad == 0) ? 0 : pad->GetTouch(m_touchId, 1);
				if (touch != 0)
				{
					m_x = touch->m_x;
					m_y = touch->m_y;
				}
			}

			if (m_state == kState_Held)
			{
				events |= kEvent_Down;
				m_deltaX = 0.0f;
				m_deltaY = 0.0f;
				if (touch == 0 || (touch->m_flags & kTouch_Down) == 0 || m_suppress != 0)
				{
					events |= kEvent_Released;
					m_state = kState_Idle;
					m_touchId = 0;
				}
			}
			else if (m_state == kState_Pressed)
			{
				events |= kEvent_Down;
				if (touch != 0 && (touch->m_heldSeconds >= pad->m_dragDelay ||
					pad->OutDragRange(touch->m_x - touch->m_startX, touch->m_y - touch->m_startY)) && m_suppress == 0)
				{
					m_state = kState_Dragging;
					m_dragX = touch->m_x;
					events |= kEvent_Dragging | kEvent_DragStarted;
					m_dragY = touch->m_y;
					m_deltaX = m_dragX - m_lastDragX;
					m_deltaY = m_dragY - m_lastDragY;
				}
				else if (touch == 0 || (touch->m_flags & kTouch_Down) == 0 || m_suppress != 0)
				{
					m_deltaX = 0.0f;
					m_deltaY = 0.0f;
					if (m_touchId != 0)
					{
						// a tap: reported now, the release on the next update
						m_touchId = 0;
						events |= kEvent_Tapped;
					}
					else
					{
						events |= kEvent_Released;
						m_state = kState_None;
					}
				}
			}
			else if (m_state == kState_Dragging)
			{
				events |= kEvent_Down | kEvent_Dragging;
				if (touch != 0)
				{
					m_dragX = touch->m_x;
					m_dragY = touch->m_y;
				}
				m_deltaX = m_dragX - m_lastDragX;
				m_deltaY = m_dragY - m_lastDragY;
				if (touch == 0 || (touch->m_flags & kTouch_Down) == 0 || m_suppress != 0)
				{
					m_deltaX = 0.0f;
					m_deltaY = 0.0f;
					events |= kEvent_Released;
					m_state = kState_None;
				}
			}

			// a touch held down repeats
			if ((m_state == kState_Pressed || m_state == kState_Dragging) && touch != 0 &&
				(touch->m_flags & kTouch_Down) != 0 && m_suppress == 0 && pad->m_repeatInterval > 0.0f)
			{
				const float held = touch->m_heldSeconds - pad->m_repeatDelay;
				if (held >= 0.0f)
				{
					int repeats = static_cast<int>(floor(held / pad->m_repeatInterval));
					if (repeats >= 0xFFFF)
					{
						repeats = 0xFFFF;
					}
					events |= kEvent_Repeating;
					if (static_cast<int>(m_repeatCount) < repeats)
					{
						++m_repeatCount;
						events |= kEvent_Repeat;
						if (static_cast<int>(m_repeatCount) < repeats - 3)
						{
							m_repeatCount = static_cast<unsigned short>(repeats - 3);
						}
					}
				}
			}
		}
	}
	else
	{
		// no touch followed: pick one up
		m_touchId = 0;
		bool idle = true;
		if (m_enabled != 0 && pad != 0)
		{
			if (frames == 0)
			{
				idle = false;
			}
			else if (pad->m_eventCounts[kList_Began] != 0)
			{
				touch = pad->GetTouch(pad->m_events[kList_Began][0], 0);
			}
			else
			{
				const unsigned char count = pad->m_eventCounts[kList_Active];
				if (count != 0 && m_suppress == 0)
				{
					if (frames > 2)
					{
						// frames were missed: a young touch that began during them
						float youngest = -1.0f;
						for (int i = 0; i < count; ++i)
						{
							const SlTouch* const candidate = pad->GetTouch(pad->GetDragRange(i), 0);
							if (candidate != 0 && candidate->m_heldSeconds < 1.0f && (candidate->m_flags & kTouch_Down) != 0 && (candidate->m_flags & kTouch_Claimed) == 0 &&
								static_cast<unsigned short>(m_lastFrame - candidate->m_frame) < frames &&
								youngest < candidate->m_heldSeconds)
							{
								youngest = candidate->m_heldSeconds;
								touch = candidate;
							}
						}
					}
					if (touch == 0 && m_state == kState_None)
					{
						const float maxHeld = pad->m_pickupSeconds;
						float youngest = -1.0f;
						for (int i = 0; i < count; ++i)
						{
							const SlTouch* const candidate = pad->GetTouch(pad->GetDragRange(i), 0);
							if (candidate != 0 && candidate->m_heldSeconds < maxHeld && (candidate->m_flags & kTouch_Down) != 0 &&
								(candidate->m_flags & kTouch_Claimed) == 0 && youngest < candidate->m_heldSeconds)
							{
								youngest = candidate->m_heldSeconds;
								touch = candidate;
							}
						}
					}
				}
			}
		}

		if (touch != 0)
		{
			idle = false;
			m_touchId = touch->m_startId;
			m_state = kState_Pressed;
			m_startX = touch->m_startX;
			events |= kEvent_Down | kEvent_Pressed;
			m_startY = touch->m_startY;
			m_x = touch->m_x;
			m_repeatCount = 0;
			m_y = touch->m_y;
			m_dragX = m_startX;
			m_dragY = m_startY;
			m_lastDragX = m_startX;
			m_lastDragY = m_startY;
			m_deltaX = 0.0f;
			m_deltaY = 0.0f;

			const unsigned int interval = pad->m_doubleTapTicks;
			if (interval != 0)
			{
				const DWORD now = GetTickCount();
				if (m_tapTicks != 0)
				{
					if (now - m_tapTicks <= interval)
					{
						if (m_tapCount < 0xFF)
						{
							++m_tapCount;
						}
						events |= kEvent_MultiTap;
						if (m_tapCount == 2)
						{
							events |= kEvent_DoubleTap;
						}
					}
					else
					{
						if (m_tapCount == 1)
						{
							events |= kEvent_SingleTap;
						}
						events |= kEvent_TapsOver;
						m_tapCount = 1;
					}
				}
				else
				{
					m_tapCount = 1;
				}
				m_tapTicks = now;
			}
		}
		if (idle && frames != 0)
		{
			m_state = kState_Idle;
		}
	}

	m_suppress = 0;
	if (m_tapTicks != 0)
	{
		events |= kEvent_TapPending;
	}
	m_events = events;
}

// Update with the touch to pick up given (its id; 0xFFFF for none) instead of searching the pad:
// a pressed touch turns into a drag at once while it stays down.
void SlSingleTouchTracker::Update(SlTouchPad* pad, unsigned int id)
{
	unsigned short frames;
	if (pad == 0)
	{
		EndTouch(0);
		m_lastFrame = 0;
		frames = 1;
	}
	else
	{
		frames = (m_lastFrame == 0) ? 0 : static_cast<unsigned short>(pad->m_frame - m_lastFrame);
		m_lastFrame = pad->m_frame;
	}

	unsigned short taps = 0;
	if (m_tapTicks != 0)
	{
		unsigned int interval = 0;
		if (pad != 0 && m_suppress == 0)
		{
			interval = pad->m_doubleTapTicks;
		}
		if (GetTickCount() - m_tapTicks >= interval)
		{
			if (m_tapCount == 1)
			{
				taps = kEvent_SingleTap;
			}
			taps |= kEvent_TapsOver;
			m_tapTicks = 0;
			m_tapCount = 0;
		}
	}

	unsigned short events;
	const SlTouch* touch = 0;
	if (m_state != kState_None && m_state != kState_Idle)
	{
		if (m_state == kState_Ended || m_state == kState_Cancelled)
		{
			m_lastDragX = m_dragX;
			m_tapTicks = 0;
			m_lastDragY = m_dragY;
			m_state = kState_Idle;
			m_touchId = 0;
			m_deltaX = 0.0f;
			m_tapCount = 0;
			m_suppress = 0;
			m_deltaY = 0.0f;
			events = kEvent_Reset;
		}
		else
		{
			m_lastDragX = m_dragX;
			m_lastDragY = m_dragY;
			if (m_enabled != 0)
			{
				touch = (pad == 0) ? 0 : pad->GetTouch(m_touchId, 1);
				if (touch != 0)
				{
					m_x = touch->m_x;
					m_y = touch->m_y;
				}
			}

			events = taps;
			if (m_state == kState_Held)
			{
				m_deltaX = 0.0f;
				m_deltaY = 0.0f;
				events |= kEvent_Down;
				if (touch == 0 || (touch->m_flags & kTouch_Down) == 0 || m_suppress != 0)
				{
					m_state = kState_Idle;
					m_touchId = 0;
					events |= kEvent_Released;
				}
			}
			else if (m_state == kState_Pressed)
			{
				events |= kEvent_Down;
				if (touch == 0 || m_suppress != 0)
				{
					m_deltaX = 0.0f;
					m_deltaY = 0.0f;
					if (m_touchId == 0)
					{
						m_state = kState_None;
						events |= kEvent_Released;
					}
					else
					{
						m_touchId = 0;
						events |= kEvent_Tapped;
					}
				}
				else
				{
					m_state = kState_Dragging;
					m_dragX = touch->m_x;
					m_dragY = touch->m_y;
					m_deltaX = m_dragX - m_lastDragX;
					m_deltaY = m_dragY - m_lastDragY;
					events |= kEvent_Dragging | kEvent_DragStarted;
				}
			}
			else if (m_state == kState_Dragging)
			{
				events |= kEvent_Down | kEvent_Dragging;
				if (touch != 0)
				{
					m_dragX = touch->m_x;
					m_dragY = touch->m_y;
				}
				m_deltaX = m_dragX - m_lastDragX;
				m_deltaY = m_dragY - m_lastDragY;
				if (touch == 0 || (touch->m_flags & kTouch_Down) == 0 || m_suppress != 0)
				{
					m_deltaX = 0.0f;
					m_deltaY = 0.0f;
					m_state = kState_None;
					events |= kEvent_Released;
				}
			}

			if ((m_state == kState_Pressed || m_state == kState_Dragging) && touch != 0 &&
				(touch->m_flags & kTouch_Down) != 0 && m_suppress == 0 && 0.0f < pad->m_repeatInterval)
			{
				const float held = touch->m_heldSeconds - pad->m_repeatDelay;
				if (held >= 0.0f)
				{
					int repeats = static_cast<int>(floor(held / pad->m_repeatInterval));
					if (repeats >= 0xFFFF)
					{
						repeats = 0xFFFF;
					}
					events |= kEvent_Repeating;
					if (static_cast<int>(m_repeatCount) < repeats)
					{
						++m_repeatCount;
						events |= kEvent_Repeat;
						if (static_cast<int>(m_repeatCount) < repeats - 3)
						{
							m_repeatCount = static_cast<unsigned short>(repeats - 3);
						}
					}
				}
			}
		}
	}
	else
	{
		// no touch followed: pick up the given one
		m_touchId = 0;
		events = taps;
		if (m_enabled != 0 && pad != 0 && static_cast<unsigned short>(id) != 0xFFFF)
		{
			touch = pad->GetTouch(id, 0);
		}
		if (touch == 0)
		{
			if (frames != 0)
			{
				m_state = kState_Idle;
			}
		}
		else
		{
			m_touchId = touch->m_startId;
			m_state = kState_Pressed;
			m_startX = touch->m_startX;
			events |= kEvent_Down | kEvent_Pressed;
			m_startY = touch->m_startY;
			m_x = touch->m_x;
			m_repeatCount = 0;
			m_y = touch->m_y;
			m_dragX = m_startX;
			m_dragY = m_startY;
			m_lastDragX = m_startX;
			m_lastDragY = m_startY;
			m_deltaX = 0.0f;
			m_deltaY = 0.0f;

			const unsigned int interval = pad->m_doubleTapTicks;
			if (interval != 0)
			{
				const DWORD now = GetTickCount();
				if (m_tapTicks == 0)
				{
					m_tapCount = 1;
				}
				else if (now - m_tapTicks > interval)
				{
					if (m_tapCount == 1)
					{
						events |= kEvent_SingleTap;
					}
					events |= kEvent_TapsOver;
					m_tapCount = 1;
				}
				else
				{
					if (m_tapCount != 0xFF)
					{
						++m_tapCount;
					}
					events |= kEvent_MultiTap;
					if (m_tapCount == 2)
					{
						events |= kEvent_DoubleTap;
					}
				}
				m_tapTicks = now;
			}
		}
	}

	m_suppress = 0;
	if (m_tapTicks != 0)
	{
		events |= kEvent_TapPending;
	}
	m_events = events;
}
