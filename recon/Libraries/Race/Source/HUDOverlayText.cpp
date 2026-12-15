// The scrolling text line in the middle of the HUD: a ring of eight queued items (each a sized string, the scroll
// duration and the state: free, queued, scrolling), the item being shown, the next free item, the fade and "hidden".
// The text is passed to sprintf_s as the format string.
#include "CurrentKeyFrameState.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDOverlay_Text.h"
#include "ToolSceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include <stdio.h>
#include <math.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include "SeCore/Common/SeTickRate.h"

namespace
{
	const int kNumEntries = 8;

	const float kStartX = 1300.0f;
	const float kEndX = 100.0f;
	const float kDefaultSpeed = 4.0f;
	const float kFadeSpeed = 4.0f;
	const unsigned int kKeyframe_Scrolling = HUDHash_ON;
	const unsigned int kKeyframe_Done = HUDHash_OFF;
}

unsigned int g_HUDOverlayText_k_CENTRAL_TEXT_GROUP = Hash("HUD_OVERLAY_SCENE\\CENTRAL_INFO_SCROLL_TEXT");  // 0x00C563C4
unsigned int g_HUDOverlayText_k_CENTRAL_TEXT = Hash("HUD_OVERLAY_SCENE\\MESSAGE_TEXT");  // 0x00C563C8
unsigned int g_HUDOverlayText_FadeObject = Hash("HUD_OVERLAY_SCENE\\BGBAR");  // 0x00C563CC
unsigned int g_HUDOverlayText_FadeKeyframeSet = Hash("KEYFRAME_OFF");  // 0x00C563D0
unsigned int g_HUDOverlayText_FadeKeyframe = Hash("KEYFRAME_ON");  // 0x00C563D4

void HUD::HUDOverlay_Text::Show()
{
	ToolSceneManager()->ShowObject(g_HUDOverlayText_k_CENTRAL_TEXT_GROUP, true);
	m_hidden = 0;
}

void HUD::HUDOverlay_Text::Hide()
{
	ToolSceneManager()->HideObject(g_HUDOverlayText_k_CENTRAL_TEXT_GROUP, true);
	m_hidden = 1;
}

void HUD::HUDOverlay_Text::QueueString(const char* text, float duration)
{
	if (text == 0)
	{
		return;
	}
	if (m_items[m_next].m_state != kItem_Free)
	{
		return;
	}

	m_items[m_next].m_duration = duration;
	sprintf_s(m_items[m_next].m_text.m_pBuffer, m_items[m_next].m_text.m_uSize, text);
	m_items[m_next].m_state = kItem_Queued;
	++m_next;
	if (m_next == kNumEntries)
	{
		m_next = 0;
	}
}

void OverrideXPosition(unsigned int object, float x)
{
	CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
	if (state != 0)
	{
		state->m_x = x * 0.00078125f;
		ToolSceneManager()->SetOverrideType(object, OverrideType_Position);
		// not in the original: the ticker scrolls at the frame's time (it does at each display frame in the drawing group:
		// SeTickRate::g_hudPerFrame)
		if (SeTickRate::g_hudPerFrame == 0)
		{
			SumoToolFrame_Track(object);
		}
	}
}

// a queued item starts at x = 1300 and scrolls left to 100 - its pixel width (the text object k_CENTRAL_TEXT) over its
// duration (4 px per frame time when it has none), the group showing keyframe 0x74E7E7BC while it scrolls and 0xFBC94A42 when
// done; then the next item. While something scrolls the fade rises to 1 (4 per second), otherwise it falls to 0, and the fade
// object (with its keyframes) follows it. Nothing is drawn while hidden. OverrideXPosition places an object at an x position in
// 1280-wide screen units.
void HUD::HUDOverlay_Text::Update(float dt)
{
	QueuedItem& item = m_items[m_current];
	bool active = true;
	if (item.m_state == kItem_Queued)
	{
		ToolSceneManager()->ChangeTextObjectString(g_HUDOverlayText_k_CENTRAL_TEXT, &item.m_text);
		const float width = static_cast<float>(static_cast<unsigned int>(ToolSceneManager()->GetStringPixelWidth(g_HUDOverlayText_k_CENTRAL_TEXT)));
		item.m_x = kStartX;
		const float endX = kEndX - width;
		item.m_endX = endX;
		item.m_speed = 0.0f < item.m_duration ? static_cast<float>(fabs(endX - kStartX)) / item.m_duration : kDefaultSpeed;
		if (m_hidden == 0)
		{
			ToolSceneManager()->SetToKeyframe(g_HUDOverlayText_k_CENTRAL_TEXT_GROUP, kKeyframe_Scrolling, true);
			OverrideXPosition(g_HUDOverlayText_k_CENTRAL_TEXT, item.m_x);
		}
		item.m_state = kItem_Scrolling;
	}
	else if (item.m_state == kItem_Scrolling)
	{
		const float x = item.m_x - item.m_speed * dt;
		item.m_x = x;
		if (x <= item.m_endX)
		{
			item.m_x = item.m_endX;
			item.m_state = kItem_Free;
			++m_current;
			if (kNumEntries <= m_current)
			{
				m_current = 0;
			}
			if (m_hidden == 0)
			{
				ToolSceneManager()->SetToKeyframe(g_HUDOverlayText_k_CENTRAL_TEXT_GROUP, kKeyframe_Done, true);
			}
		}
		if (m_hidden != 0)
		{
			return;
		}
		OverrideXPosition(g_HUDOverlayText_k_CENTRAL_TEXT, item.m_x);
	}
	else
	{
		active = false;
	}
	if (m_hidden != 0)
	{
		return;
	}
	if (active)
	{
		if (1.0f > m_fade)
		{
			const float next = dt * kFadeSpeed + m_fade;
			m_fade = !(next > 1.0f) ? next : 1.0f;
		}
	}
	else if (0.0f < m_fade)
	{
		const float next = m_fade - dt * kFadeSpeed;
		m_fade = !(0.0f > next) ? next : 0.0f;
	}
	ToolSceneManager()->SetObjectKeyframeByHash(g_HUDOverlayText_FadeObject, g_HUDOverlayText_FadeKeyframeSet, g_HUDOverlayText_FadeKeyframe, m_fade, true);
}

// every item emptied (no duration, no text), the ring back at its start, no fade, and
// the group on its "done" keyframe.
void HUD::HUDOverlay_Text::Reset()
{
	for (int i = 0; i < kNumEntries; ++i)
	{
		m_items[i].m_duration = 0.0f;
		m_items[i].m_text.m_pBuffer[0] = 0;
	}
	m_fade = 0.0f;
	m_current = 0;
	m_next = 0;
	ToolSceneManager()->SetToKeyframe(g_HUDOverlayText_k_CENTRAL_TEXT_GROUP, kKeyframe_Done, true);
}

// Construction and destruction: the eight items each hold a 0x80-byte sized string.
HUD::HUDOverlay_Text::QueuedItem::QueuedItem()
	: m_text(128)
{
	m_duration = 0.0f;
	m_x = 0.0f;
	m_endX = 0.0f;
	m_state = kItem_Free;
}

HUD::HUDOverlay_Text::HUDOverlay_Text()
{
	m_hidden = 1;
}

HUD::HUDOverlay_Text::~HUDOverlay_Text()
{
}
