#include "SlGamepad.h"
#include "SlTouchPad.h"
#include "SlTouchPad.inl"
#include "SlMemory/Common/SlMemory.h"
#include "SlTouchPad_Platform.h"
#include "SlSingleTouchTracker.h"
#include "SlInputDevice.h"
#include "SlInputDevices.h"
#include "SlMouse_Platform.h"
#include <windows.h>
#include <string.h>
#include <vector>
#include <new>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	enum TouchState
	{
		kTouch_None = 0,
		kTouch_Began = 1,
		kTouch_Held = 2,
		kTouch_Ending = 3
	};
}

float g_SlMouseTouchPad_width = 960.0f;  // 0x00B15458
float g_SlMouseTouchPad_height = 544.0f;  // 0x00B1545C

// a point through the transform, clamped to the rectangle
void SlTouchPad::Transform(float* out, float x, float y)
{
	float mappedX = x * m_xFromX + y * m_xFromY + m_xOffset;
	const float mappedY = x * m_yFromX + m_yFromY * y + m_yOffset;
	if (mappedX < m_minX)
	{
		mappedX = m_minX;
	}
	else if (m_maxX < mappedX)
	{
		mappedX = m_maxX;
	}
	out[0] = mappedX;
	if (mappedY < m_minY)
	{
		out[1] = m_minY;
		return;
	}
	out[1] = m_maxY < mappedY ? m_maxY : mappedY;
}

void SlTouchPad::Update()
{
	m_frame += 2;
	UpdateTouchDatabase();
	m_tracker.Update(this);
}

// the event lists emptied (unless kept)
void SlTouchPad::ClearAllTouches(int keep)
{
	if (keep != 0)
	{
		return;
	}
	memset(m_eventCounts, 0, sizeof(m_eventCounts));
	memset(m_events[0], 0xFF, sizeof(m_events[0]));
	memset(m_events[1], 0xFF, sizeof(m_events[1]));
	memset(m_events[2], 0xFF, sizeof(m_events[2]));
	memset(m_events[3], 0xFF, sizeof(m_events[3]));
}

// a touch taken out of the event lists (unless kept)
void SlTouchPad::ClearTouch(short id, int keep)
{
	if (keep != 0)
	{
		return;
	}
	for (unsigned char i = 0; i < m_eventCounts[kList_Began]; ++i)
	{
		if (static_cast<short>(m_events[kList_Began][i]) == id)
		{
			--m_eventCounts[kList_Began];
			m_events[kList_Began][i] = m_events[kList_Began][m_eventCounts[kList_Began]];
			break;
		}
	}
	for (unsigned char i = 0; i < m_eventCounts[kList_Ended]; ++i)
	{
		if (static_cast<short>(m_events[kList_Ended][i]) == id)
		{
			--m_eventCounts[kList_Ended];
			m_events[kList_Ended][i] = m_events[kList_Ended][m_eventCounts[kList_Ended]];
			break;
		}
	}
	for (unsigned char i = 0; i < m_eventCounts[kList_Moved]; ++i)
	{
		if (static_cast<short>(m_events[kList_Moved][i]) == id)
		{
			--m_eventCounts[kList_Moved];
			m_events[kList_Moved][i] = m_events[kList_Moved][m_eventCounts[kList_Moved]];
			break;
		}
	}
	for (unsigned char i = 0; i < m_eventCounts[kList_Active]; ++i)
	{
		if (static_cast<short>(m_events[kList_Active][i]) == id)
		{
			--m_eventCounts[kList_Active];
			m_events[kList_Active][i] = m_events[kList_Active][m_eventCounts[kList_Active]];
			break;
		}
	}
}

// a movement (in touch coordinates) beyond the drag range (measured in mapped space)
int SlTouchPad::OutDragRange(float dx, float dy) const
{
	const float x = (dy * m_xFromX - dx * m_yFromX) * m_rangeScale;
	const float y = dx * m_yFromY - m_xFromY * dy;
	const float determinant = m_yFromY * m_xFromX - m_yFromX * m_xFromY;
	const float range = determinant * m_dragRangeFactor * m_rangeScale;
	return x * x + y * y >= range * range;
}

// the transform from three rectangles (the source, its active part, the destination) and a
// rotation (0 .. 3 quarter turns): the active part maps onto the destination
void SlTouchPad::SetTransformHelper(const SlTouchPadXFormConfig& config, unsigned int rotation)
{
	const float sourceX = config.m_sourceLeft;
	const float sourceY = config.m_sourceTop;
	const float scaleX = 1.0f / (config.m_sourceRight - config.m_sourceLeft);
	const float scaleY = 1.0f / (config.m_sourceBottom - config.m_sourceTop);
	float left = scaleX * (config.m_activeLeft - sourceX);
	float top = scaleY * (config.m_activeTop - sourceY);
	float right = (config.m_activeRight - sourceX) * scaleX;
	float bottom = (config.m_activeBottom - sourceY) * scaleY;
	if (left < 0.0f)
	{
		left = 0.0f;
	}
	if (top < 0.0f)
	{
		top = 0.0f;
	}
	if (right > 1.0f)
	{
		right = 1.0f;
	}
	if (bottom > 1.0f)
	{
		bottom = 1.0f;
	}
	float a;
	float b;
	float c;
	float d;
	float offsetX;
	float offsetY;
	float u0;
	float u1;
	float v0;
	float v1;
	switch (rotation & 3)
	{
	case 1:
		a = 0.0f;
		b = 1.0f;
		c = -1.0f;
		d = 0.0f;
		offsetX = 0.0f;
		offsetY = 1.0f;
		u0 = top;
		u1 = bottom;
		v0 = 1.0f - right;
		v1 = 1.0f - left;
		break;
	case 2:
		a = -1.0f;
		b = 0.0f;
		c = 0.0f;
		d = -1.0f;
		offsetX = 1.0f;
		offsetY = 1.0f;
		u0 = 1.0f - right;
		u1 = 1.0f - left;
		v0 = 1.0f - bottom;
		v1 = 1.0f - top;
		break;
	case 3:
		a = 0.0f;
		b = -1.0f;
		c = 1.0f;
		d = 0.0f;
		offsetX = 1.0f;
		offsetY = 0.0f;
		u0 = 1.0f - bottom;
		u1 = 1.0f - top;
		v0 = left;
		v1 = right;
		break;
	default:
		a = 1.0f;
		b = 0.0f;
		c = 0.0f;
		d = 1.0f;
		offsetX = 0.0f;
		offsetY = 0.0f;
		u0 = left;
		u1 = right;
		v0 = top;
		v1 = bottom;
		break;
	}
	const float destinationX = config.m_left;
	const float destinationY = config.m_top;
	const float width = config.m_right - config.m_left;
	const float height = config.m_bottom - config.m_top;
	float minX = destinationX + width * u0;
	float maxX = width * u1 + destinationX;
	if (minX > maxX)
	{
		const float swap = minX;
		minX = maxX;
		maxX = swap;
	}
	float minY = destinationY + height * v0;
	float maxY = height * v1 + destinationY;
	if (minY > maxY)
	{
		const float swap = minY;
		minY = maxY;
		maxY = swap;
	}
	m_minX = minX;
	m_maxX = maxX;
	m_minY = minY;
	m_maxY = maxY;
	const float xx = a * scaleX * width;
	const float xy = b * scaleY * width;
	const float yx = c * height * scaleX;
	const float yy = scaleY * height * d;
	m_xFromX = xx;
	m_yFromX = yx;
	m_xFromY = xy;
	m_yFromY = yy;
	m_xOffset = ((offsetX * width + destinationX) - sourceX * xx) - sourceY * xy;
	m_yOffset = ((destinationY + offsetY * height) - yx * sourceX) - sourceY * yy;
	ClearAllTouches(1);
}

// the pad mapped onto a screen area (the source rectangle from the pad)
void SlTouchPad::SetTransform(float x, float y, float width, float height, unsigned int rotation)
{
	SlTouchPadXFormConfig config;
	FillInXFormConfig(config);
	config.m_left = x;
	config.m_top = y;
	config.m_right = width;
	config.m_bottom = height;
	SetTransformHelper(config, rotation);
	m_hasTransform = 1;
}

SlTouchPad::SlTouchPad()
{
	m_xFromX = 1.0f;
	memset(m_eventCounts, 0, sizeof(m_eventCounts));
	m_xFromY = 0.0f;
	m_xOffset = 0.0f;
	m_hasTransform = 0;
	m_yFromX = 0.0f;
	m_frame = 1;
	m_yOffset = 0.0f;
	m_doubleTapTicks = 300;
	m_yFromY = 1.0f;
	m_minX = -SL_F32_MAX;
	m_minY = -SL_F32_MAX;
	m_maxX = SL_F32_MAX;
	m_maxY = SL_F32_MAX;
	m_dragRangeFactor = 10.0f;
	m_dragDelay = 0.6f;
	m_rangeScale = 1.0f;
	m_repeatDelay = 0.4f;
	m_repeatInterval = 0.1f;
	m_pickupSeconds = 0.15f;
}

void SlMouseTouchPad::FillInXFormConfig(SlTouchPadXFormConfig& config) const
{
	config.m_sourceLeft = 0.0f;
	config.m_activeLeft = 0.0f;
	config.m_sourceTop = 0.0f;
	config.m_activeTop = 0.0f;
	config.m_sourceRight = g_SlInput_screenWidth;
	config.m_activeRight = g_SlInput_screenWidth;
	config.m_sourceBottom = g_SlInput_screenHeight;
	config.m_activeBottom = g_SlInput_screenHeight;
}

// The mouse button is one touch: last frame's states move on (began becomes held, ending ends),
// a release ends the pressed touch, a press starts one at the cursor (unless the first press is
// to be skipped) and holding moves it; then this frame's events. The start puts the cursor's x
// in both the raw x and y (and the start ones).
void SlMouseTouchPad::UpdateTouchDatabase()
{
	m_record.m_touch.m_flags &= ~kTouch_New;
	m_lastRecord.m_id = 0;
	memset(m_eventCounts, 0, sizeof(m_eventCounts));
	if (m_record.m_state == kTouch_Began)
	{
		m_record.m_touch.m_flags |= kTouch_WasDown;
		m_record.m_state = kTouch_Held;
	}
	else if (m_record.m_state == kTouch_Ending)
	{
		m_events[kList_Ended][m_eventCounts[kList_Ended]++] = m_record.m_id;
		m_record.m_touch.m_flags &= ~kTouch_PadBits;
		m_record.m_state = kTouch_None;
		memcpy(&m_lastRecord, &m_record, sizeof(SlTouchRecord));
		m_record.m_id += kTouchId_CountStep;
		if ((m_record.m_id & kTouchId_CountMask) == 0)
		{
			m_record.m_id += kTouchId_CountStep;
		}
		m_touchId = 0;
	}
	if (m_touching != 0 && m_buttonDown == 0)
	{
		const unsigned short id = m_touchId;
		m_touching = 0;
		if (id != 0)
		{
			m_events[kList_Ended][m_eventCounts[kList_Ended]++] = id;
			m_record.m_touch.m_flags &= ~kTouch_PadBits;
			m_record.m_state = kTouch_None;
			memcpy(&m_lastRecord, &m_record, sizeof(SlTouchRecord));
			m_record.m_id += kTouchId_CountStep;
			if ((m_record.m_id & kTouchId_CountMask) == 0)
			{
				m_record.m_id += kTouchId_CountStep;
			}
			m_touchId = 0;
		}
	}
	if (m_buttonDown != 0)
	{
		if (m_touching != 0)
		{
			if (m_touchId != 0)
			{
				const DWORD now = GetTickCount();
				m_record.m_lastTicks = now;
				float held = static_cast<float>(now - m_record.m_startTicks);
				held /= 1000.0f;
				if (held > 131072.0f)
				{
					held = 131072.0f;
				}
				else if (held < 0.0f)
				{
					held = 0.0f;
				}
				m_record.m_touch.m_heldSeconds = held;
				m_record.m_x = m_cursorX;
				m_record.m_y = m_cursorY;
				Transform(&m_record.m_touch.m_x, m_cursorX, m_cursorY);
				m_record.m_touch.m_flags &= ~kTouch_Moved;
				m_record.m_touch.m_touchState = 0;
			}
		}
		else
		{
			m_touching = 1;
			if (m_skipPress != 0)
			{
				m_touchId = 0;
			}
			else
			{
				m_touchId = m_record.m_id;
				const DWORD now = GetTickCount();
				m_record.m_lastTicks = now;
				m_record.m_startTicks = now;
				m_record.m_state = kTouch_Began;
				const float x = m_cursorX;
				m_record.m_x = x;
				m_record.m_startX = x;
				m_record.m_touch.m_startId = m_record.m_id;
				const float y = m_cursorX;
				m_record.m_y = y;
				m_record.m_startY = y;
				m_record.m_touch.m_frame = m_frame;
				m_record.m_touch.m_heldSeconds = 0.0f;
				m_record.m_touch.m_flags = kTouch_New | kTouch_Down;
				Transform(&m_record.m_touch.m_x, m_cursorX, m_cursorY);
				m_record.m_touch.m_startX = m_record.m_touch.m_x;
				m_record.m_touch.m_startY = m_record.m_touch.m_y;
				m_record.m_touch.m_touchState = 0;
			}
		}
	}
	m_skipPress = 0;
	if (m_record.m_state != kTouch_None)
	{
		const unsigned short id = m_record.m_id;
		m_events[kList_Active][m_eventCounts[kList_Active]++] = id;
		if (m_record.m_state == kTouch_Held)
		{
			m_events[kList_Moved][m_eventCounts[kList_Moved]++] = id;
		}
		else
		{
			m_events[kList_Began][m_eventCounts[kList_Began]++] = id;
		}
	}
}

// Nothing to power.
void SlTouchPad::SetPowered(unsigned int, unsigned int)
{
}

// the one touch (or last frame's copy when asked) if it has the id; 0 otherwise
const SlTouch* SlMouseTouchPad::GetTouch(unsigned int id, int previous) const
{
	if (m_record.m_id == static_cast<unsigned short>(id))
	{
		return &m_record.m_touch;
	}
	if (previous != 0 && m_lastRecord.m_id == static_cast<unsigned short>(id))
	{
		return &m_lastRecord.m_touch;
	}
	return 0;
}

// the touch cancelled (made to end next frame when kept) or dropped, last frame's copy and the
// pressed touch's id dropped, the events cleared
void SlMouseTouchPad::ClearAllTouches(int keep)
{
	if (m_record.m_state != kTouch_None)
	{
		if (keep != 0)
		{
			m_record.m_state = kTouch_Ending;
		}
		else
		{
			m_record.m_id += kTouchId_CountStep;
			if ((m_record.m_id & kTouchId_CountMask) == 0)
			{
				m_record.m_id += kTouchId_CountStep;
			}
			m_record.m_touch.m_flags = 0;
			m_record.m_state = kTouch_None;
		}
	}
	m_lastRecord.m_id = 0;
	m_touchId = 0;
	SlTouchPad::ClearAllTouches(0);
}

// the touch of that id cancelled or dropped.
void SlMouseTouchPad::ClearTouch(short id, int cancel)
{
	if (m_record.m_id == static_cast<unsigned short>(id))
	{
		if (cancel != 0)
		{
			if (m_record.m_state != kTouch_None)
			{
				m_record.m_state = kTouch_Ending;
			}
		}
		else
		{
			m_record.m_id += kTouchId_CountStep;
			if ((m_record.m_id & kTouchId_CountMask) == 0)
			{
				m_record.m_id += kTouchId_CountStep;
			}
			m_record.m_touch.m_flags = 0;
			m_record.m_state = kTouch_None;
		}
	}
	if (m_pendingRelease == 0)
	{
		m_pendingRelease = 0;
	}
	if (m_touchId == static_cast<unsigned short>(id))
	{
		m_touchId = 0;
	}
	SlTouchPad::ClearTouch(id, 0);
}

// the touch pad a mouse drives
SlMouseTouchPad::SlMouseTouchPad()
{
	m_cursorX = 0;
	m_cursorY = 0;
	m_dragRangeFactor = 10.0f;
	m_lastRecord.m_id = 0;
	m_touching = 0;
	m_skipPress = 1;
	m_buttonDown = 0;
	m_record.m_id = kTouchId_CountStep;
	m_record.m_state = kTouch_None;
	m_lastRecord.m_state = kTouch_None;
	SetTransform(0.0f, 0.0f, g_SlMouseTouchPad_width, g_SlMouseTouchPad_height, 0);
	m_hasTransform = 0;
}
