#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SlInput/Common/SlTouchPad_Platform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "TouchArea.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SeCore/Common/SeApp.h"
#include "SlInput/Common/SlMouse_Platform.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "SeCore/PcDx9/SeApp_Platform.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdarg.h>
#include <stdio.h>

namespace
{
	const unsigned int kMaxAreas = 64;
	const unsigned int kMaxCursors = 4;
	const unsigned int kMaxCursorAnims = 3;

	const unsigned int kTouchArea_Back = 0x80000000;
	const unsigned int kTouchArea_Left = 0x80000001;
	const unsigned int kTouchArea_Right = 0x80000002;

	const int kScreenTransform = 2;

	const unsigned int kNoObject = 0xFFFFFFFF;
	const unsigned int kMouse_Left = 0x10;
	const unsigned int kMouseChannel = 10;

	const int kSceneTransform = 3;

	const double kTouchRange = 1000.0;              // the pad's touch area (Start)
}

SlSingleTouchTracker cTouchMenuHelper::s_DefaultTouchTracker;  // 0x00BDFF98
unsigned int g_MouseCursorSceneHash = Hash("CURSOR");  // 0x00BE0034

// cTouchMenuHelper

cTouchMenuHelper::cTouchMenuHelper()
	: m_groupFlags(0), m_pTracker(0), m_pListener(0), m_pPad(0), m_pAreas(0)  // (the original left the first unset)
{
}

// the touch feedback scene goes with the helper
cTouchMenuHelper::~cTouchMenuHelper()
{
	if (ToolSceneManager()->IsSceneCreated(Hash("TOUCH_FEEDBACK")))
	{
		ToolSceneManager()->KillScene(Hash("TOUCH_FEEDBACK"));
	}
}

// The highlight of one of the three group buttons: bits 0 to 2 of the flags say it is shown, bits 3
// to 5 that it can be used (back, left and right).
void cTouchMenuHelper::PlayGroupHilightOn(unsigned int area)
{
	const unsigned int flags = m_groupFlags;
	bool shown;
	bool available;
	unsigned int group;
	if (area == kTouchArea_Back)
	{
		shown = (flags & kGroup_BackShown) != 0;
		available = (flags & kGroup_BackAvailable) != 0;
		group = Hash("TOUCHMENU\\BACK_GROUP");
	}
	else if (area == kTouchArea_Left)
	{
		shown = (flags & kGroup_LeftShown) != 0;
		available = (flags & kGroup_LeftAvailable) != 0;
		group = Hash("TOUCHMENU\\LEFT_GROUP");
	}
	else if (area == kTouchArea_Right)
	{
		shown = (flags & kGroup_RightShown) != 0;
		available = (flags & kGroup_RightAvailable) != 0;
		group = Hash("TOUCHMENU\\RIGHT_GROUP");
	}
	else
	{
		return;
	}
	if (shown && available)
	{
		ToolSceneManager()->PlayObjectAnimByHash(group, Hash("HILIGHT_START"), Hash("HILIGHT_END"), PLAYBACK_LINEAR, true);
	}
}

void cTouchMenuHelper::PlayGroupHilightOff(unsigned int area)
{
	const unsigned int flags = m_groupFlags;
	bool shown;
	bool available;
	unsigned int group;
	if (area == kTouchArea_Back)
	{
		shown = (flags & kGroup_BackShown) != 0;
		available = (flags & kGroup_BackAvailable) != 0;
		group = Hash("TOUCHMENU\\BACK_GROUP");
	}
	else if (area == kTouchArea_Left)
	{
		shown = (flags & kGroup_LeftShown) != 0;
		available = (flags & kGroup_LeftAvailable) != 0;
		group = Hash("TOUCHMENU\\LEFT_GROUP");
	}
	else if (area == kTouchArea_Right)
	{
		shown = (flags & kGroup_RightShown) != 0;
		available = (flags & kGroup_RightAvailable) != 0;
		group = Hash("TOUCHMENU\\RIGHT_GROUP");
	}
	else
	{
		return;
	}
	if (shown && available)
	{
		ToolSceneManager()->PlayObjectAnimByHash(group, Hash("HILIGHT_END"), Hash("HILIGHT_START"), PLAYBACK_LINEAR, true);
	}
}

void cTouchMenuHelper::Start()
{
	if (m_pTracker != 0)
	{
		m_pTracker->Reset();
		m_pTracker->SetEnabled(1);
	}
	if (m_pPad != 0)
	{
		// the pad's touch area is the whole screen (1000 x 1000)
		m_pPad->SetTransform(0.0f, 0.0f, static_cast<float>(kTouchRange), static_cast<float>(kTouchRange), 0);
		SlInput::ms_uMasterPowerMask |= SlInput::kPower_Touch;
		SlInput::RefreshPower();
	}
	if (m_pAreas != 0)
	{
		m_pAreas->ResetAreaStates();
	}
	if (!ToolSceneManager()->IsSceneCreated(Hash("TOUCH_FEEDBACK")))
	{
		ToolSceneManager()->CreateScene(Hash("TOUCH_FEEDBACK"), true, 0);
	}
}

void cTouchMenuHelper::Stop(bool powerDown)
{
	if (powerDown)
	{
		SlInput::ms_uMasterPowerMask &= ~SlInput::kPower_Touch;
		SlInput::RefreshPower();
	}
	if (m_pTracker != 0)
	{
		m_pTracker->Reset();
	}
	m_pAreas = 0;
}

// the front end's area list and tracker, and the first connected pad (or the touch screen)
void cTouchMenuHelper::SetDefaultPadAndTracker()
{
	m_pAreas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
	m_pTracker = &s_DefaultTouchTracker;
	SlInputDevice* device = 0;
	if (SlInput::m_Gamepad->size() > 0)
	{
		device = (*SlInput::m_Gamepad)[0];
	}
	if (device == 0 || static_cast<SlGamepad*>(device)->m_touchConnected == 0 || static_cast<SlGamepad*>(device)->m_pTouchPads[0] == 0)
	{
		m_pPad = 0;
	}
	else
	{
		m_pPad = static_cast<SlGamepad*>(device)->m_pTouchPads[0];
	}
	if (IsTouchScreenAvailable() && m_pPad == 0 && g_SlInput_Platform_touchPad != 0)
	{
		m_pPad = g_SlInput_Platform_touchPad;
	}
}

int cTouchMenuHelper::UpdateArea(TouchArea* area, unsigned int touch, float x, float y)
{
	int told = 0;
	int inside = 0;
	if ((area->m_flags & TouchArea::kFlag_OwnEdges) == 0)
	{
		const unsigned int objectHash = area->m_rect.m_objectHash;
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(objectHash);
		if (object != 0)
		{
			if ((area->m_flags & TouchArea::kFlag_WhileShown) != 0 && object->m_shown == 0)
			{
				return 0;
			}
			// the point through the scene's transform, the y moved back by half the growth of the y scale
			const SiffTransform& transform = object->m_pScene->m_transforms[kSceneTransform];
			const float transformedY = x * transform.m_matrix[3] + y * transform.m_matrix[4] + transform.m_matrix[5];
			x = x * transform.m_matrix[0] + transform.m_matrix[1] * y + transform.m_matrix[2];
			y = transformedY - (transform.m_matrix[4] - 1.0f) * 0.5f;
		}
		if (area->m_rect.m_objectHash == kNoObject)
		{
			inside = 1;
		}
	}
	else
	{
		const float transformedY = x * area->m_transformB.m_matrix[3] + y * area->m_transformB.m_matrix[4] + area->m_transformB.m_matrix[5];
		x = x * area->m_transformB.m_matrix[0] + area->m_transformB.m_matrix[1] * y + area->m_transformB.m_matrix[2];
		y = transformedY - (area->m_transformB.m_matrix[4] - 1.0f) * 0.5f;
	}
	float across = 0.0f;
	float down = 0.0f;
	if (inside == 0)
	{
		inside = area->IsPointInside(x, y, &across, &down);
	}
	const int group = (area->m_flags & TouchArea::kFlag_Group) != 0;
	const unsigned int down_ = touch & SlSingleTouchTracker::kEvent_Pressed;
	if (down_ != 0 && inside == 0)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK")) != 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"), Hash("TOUCH_FEEDBACK_ANIM_END"), Hash("TOUCH_FEEDBACK_ANIM_START"),
				PLAYBACK_LINEAR, true);
		}
		CObjectEntry* const feedback = ToolSceneManager()->GetSumoObject(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"));
		if (feedback != 0)
		{
			CurrentKeyFrameState* const state = feedback->GetKeyFrameState();
			if (state != 0)
			{
				float corners[8];
				feedback->GetCornerVerts(corners);
				state->m_x = x;
				state->m_y = y;
			}
			feedback->SetOverrideType(static_cast<OverrideType>(feedback->GetOverrideType() | OverrideType_Position));
		}
	}
	if (down_ == 0 || inside == 0)
	{
		if ((touch & SlSingleTouchTracker::kEvent_Released) != 0)
		{
			if ((area->m_flags & TouchArea::kFlag_Held) != 0)
			{
				if (inside == 0)
				{
					if (group)
					{
						PlayGroupHilightOff(area->m_id);
						told = 1;
					}
					if (m_pListener != 0)
					{
						m_pListener->TouchMenu_AreaReleasedOutside(area->m_id);
						told = 1;
					}
				}
				else if (area->m_kind == ::cTouchMenuArea::AreaType_Button)
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, area->m_id);
					told = 1;
				}
				else
				{
					if (group)
					{
						PlayGroupHilightOff(area->m_id);
						told = 1;
					}
					if (m_pListener != 0)
					{
						m_pListener->TouchMenu_AreaReleased(area->m_id);
						told = 1;
					}
				}
				area->m_flags &= ~TouchArea::kFlag_Held;
			}
		}
		else if ((touch & SlSingleTouchTracker::kEvent_Down) != 0)
		{
			if (inside == 0)
			{
				if ((area->m_flags & TouchArea::kFlag_Held) != 0 && m_pListener != 0 && m_pListener->TouchMenu_AreaRollOff(area->m_id))
				{
					area->m_flags &= ~TouchArea::kFlag_Held;
				}
			}
			else if ((area->m_flags & TouchArea::kFlag_Held) == 0 && m_pListener != 0 && m_pListener->TouchMenu_AreaRollOver(area->m_id))
			{
				area->m_flags |= TouchArea::kFlag_Held;
			}
		}
	}
	else
	{
		if (area->m_kind != ::cTouchMenuArea::AreaType_Button)
		{
			if (group)
			{
				PlayGroupHilightOn(area->m_id);
				told = 1;
			}
			if (m_pListener != 0)
			{
				m_pListener->TouchMenu_AreaPressed(area->m_id);
				told = 1;
			}
		}
		area->m_flags |= TouchArea::kFlag_Held;
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"), Hash("TOUCH_FEEDBACK_ANIM_START"), Hash("TOUCH_FEEDBACK_ANIM_END"),
			PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TOUCH_FEEDBACK\\TABLET_FLARE"), Hash("ANIM_START"), Hash("ANIM_END"), PLAYBACK_LINEAR, true);
		CObjectEntry* const feedback = ToolSceneManager()->GetSumoObject(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"));
		CObjectEntry* const flare = ToolSceneManager()->GetSumoObject(Hash("TOUCH_FEEDBACK\\TABLET_FLARE"));
		if (feedback != 0 && flare != 0)
		{
			CurrentKeyFrameState* const feedbackState = feedback->GetKeyFrameState();
			CurrentKeyFrameState* const flareState = flare->GetKeyFrameState();
			if (feedbackState != 0 && flareState != 0)
			{
				feedbackState->m_x = x;
				feedbackState->m_y = y;
				flareState->m_y = y;
				flareState->m_x = x;
			}
			feedback->SetOverrideType(static_cast<OverrideType>(feedback->GetOverrideType() | OverrideType_Position));
			flare->SetOverrideType(static_cast<OverrideType>(flare->GetOverrideType() | OverrideType_Position));
		}
	}
	if (area->m_kind == ::cTouchMenuArea::AreaType_Slider && (area->m_flags & TouchArea::kFlag_Held) != 0 && (touch & SlSingleTouchTracker::kEvent_Down) != 0)
	{
		if (across < 0.0f)
		{
			across = 0.0f;
		}
		else if (across > 1.0f)
		{
			across = 1.0f;
		}
		if (across >= 0.0f && across <= 1.0f)
		{
			across = across * 100.0f;
			if (m_pListener != 0)
			{
				m_pListener->TouchMenu_ValueChanged(area->m_id, static_cast<unsigned int>(across));
				told = 1;
			}
		}
	}
	return told;
}

void cTouchMenuHelper::Update(bool force)
{
	if (!force && (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0 || cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive != 0))
	{
		return;
	}
	if (ToolSceneManager()->IsObjectAnimFinished(Hash("TOUCH_FEEDBACK\\TABLET_FLARE")) != 0)
	{
		ToolSceneManager()->SetToKeyframe(Hash("TOUCH_FEEDBACK\\TABLET_FLARE"), Hash("0"), true);
	}
	if (m_pPad == 0 || m_pTracker == 0 || m_pAreas == 0)
	{
		return;
	}
	if ((SlInput::ms_uMasterPowerMask & SlInput::kPower_Touch) == 0)
	{
		SlInput::ms_uMasterPowerMask |= SlInput::kPower_Touch;
		SlInput::RefreshPower();
	}
	m_pTracker->Update(m_pPad);
	float x = static_cast<float>(m_pTracker->m_x / kTouchRange);
	float y = static_cast<float>(m_pTracker->m_y / kTouchRange);
	SiffScreenFit::PointFromScreen(&x, &y);  // not in the original
	const unsigned int events = m_pTracker->m_events;
	if ((events & (SlSingleTouchTracker::kEvent_Pressed | SlSingleTouchTracker::kEvent_Released | SlSingleTouchTracker::kEvent_Down)) == 0)
	{
		return;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->m_shown != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Hide();
	}
	bool told = false;
	TouchArea* everywhere = 0;
	for (unsigned int i = 0; m_pAreas != 0 && i < m_pAreas->GetNumAreas(); ++i)
	{
		TouchArea* const area = m_pAreas->GetArea(i);
		if ((area->m_flags & TouchArea::kFlag_OwnEdges) == 0 && area->m_rect.m_objectHash == kNoObject)
		{
			everywhere = area;
		}
		else if (told || UpdateArea(area, events, x, y) != 0)
		{
			told = true;
		}
	}
	if (!told && everywhere != 0)
	{
		UpdateArea(everywhere, events, x, y);
	}
}

int* __fastcall Vector3_Clear(int* vector)
{
	vector[0] = 0;
	vector[1] = 0;
	vector[2] = 0;
	return vector;
}

void cMouseCursor::DestroyCursorScene()
{
	HUD::DisplayListNode* const node = m_pDisplayList;
	if (node != 0)
	{
		node->RemoveDisplayList();
		m_pDisplayList = 0;
	}
	if (ToolSceneManager()->IsSceneCreated(g_MouseCursorSceneHash))
	{
		ToolSceneManager()->KillScene(g_MouseCursorSceneHash);
	}
}

void cMouseCursor::Hide()
{
	if (m_shown == 1)
	{
		ToolSceneManager()->HideScene(g_MouseCursorSceneHash);
		m_shown = 0;
	}
}

// asks for a cursor; the request with the lowest priority number this frame wins
void cMouseCursor::SetCursor(unsigned int cursor, int priority)
{
	if (priority <= m_requestPriority)
	{
		m_requestPriority = priority;
		m_request = cursor;
	}
}

cMouseCursor::~cMouseCursor()
{
	if (m_created == 1)
	{
		DestroyCursorScene();
	}
}

// a cursor: its id, scene object and up to three animations (per animation: slot, start, end, mode)
void cMouseCursor::AddCursor(unsigned int id, unsigned int object, unsigned int count, ...)
{
	const unsigned int index = m_cursorCount;
	if (index < kMaxCursors && count <= kMaxCursorAnims)
	{
		MouseCursorRecord cursor;
		cursor.m_id = id;
		cursor.m_object = object;
		va_list args;
		va_start(args, count);
		for (unsigned int i = 0; i < count; ++i)
		{
			const unsigned int slot = va_arg(args, unsigned int);
			if (static_cast<int>(slot) < static_cast<int>(kMaxCursorAnims))
			{
				cursor.m_anims[slot].m_start = va_arg(args, unsigned int);
				cursor.m_anims[slot].m_end = va_arg(args, unsigned int);
				cursor.m_anims[slot].m_mode = va_arg(args, unsigned int);
			}
		}
		va_end(args);
		m_cursors[index] = cursor;
		ToolSceneManager()->HideObject(cursor.m_object, true);
		++m_cursorCount;
	}
}

// moves the cursor object (screen units 0..1) unless the platform overlay is up
void cMouseCursor::SetPosition(float x, float y, int reveal)
{
	if (SumoPlatform::GetInstance()->m_pPlatform->m_overlayActive != 0)
	{
		return;
	}
	if (m_shown != 0)
	{
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(GetCurrentCursor().m_object);
		if (state != 0)
		{
			ToolSceneManager()->SetOverrideType(GetCurrentCursor().m_object,
				static_cast<OverrideType>(ToolSceneManager()->GetOverrideType(GetCurrentCursor().m_object) | OverrideType_Position));
			state->m_x = x;
			state->m_y = y;
			if (m_showPending == 1 && reveal == 1)
			{
				ToolSceneManager()->ShowObject(GetCurrentCursor().m_object, true);
				m_showPending = 0;
			}
		}
	}
	m_x = x;
	m_y = y;
}

// plays one of the shown cursor's animations (mode 1 loops, others play once backwards / forwards)
void cMouseCursor::PlayCursorAnim(int anim)
{
	if (m_shown == 0)
	{
		return;
	}
	const MouseCursorRecord& cursor = GetCurrentCursor();
	const unsigned int start = cursor.m_anims[anim].m_start;
	const unsigned int end = cursor.m_anims[anim].m_end;
	const unsigned int mode = cursor.m_anims[anim].m_mode;
	if (start != 0 && end != 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(cursor.m_object, start, start, end, PLAYBACK_LINEAR, mode != 1 ? 1 : -1, true);
	}
}

// cMouseCursor

cMouseCursor::cMouseCursor()
	: m_current(kCursor_Pointer), m_created(0), m_shown(0), m_showPending(1), m_x(0.0f), m_y(0.0f), m_cursorCount(0), m_pDisplayList(0),
	m_requestPriority(kPriority_None), m_request(kCursor_None)
{
}

void cMouseCursor::Show()
{
	if (m_shown == 0)
	{
		ToolSceneManager()->ShowScene(g_MouseCursorSceneHash);
		m_shown = 1;
		SetPosition(m_x, m_y, 1);
	}
}

// applies this frame's cursor request
void cMouseCursor::Update()
{
	if (m_requestPriority == kPriority_None || m_request == kCursor_None)
	{
		return;
	}
	if (m_request != m_current)
	{
		ToolSceneManager()->HideObject(GetCurrentCursor().m_object, true);
		m_current = m_request;
		m_showPending = 1;
		PlayCursorAnim(0);
	}
	m_request = kCursor_None;
	m_requestPriority = kPriority_None;
	SetPosition(m_x, m_y, 0);
}

// once: the cursor's display list ("CURSOR_OVERLAY") and the cursor scene on it, shown or hidden
// as the cursor is, with its two cursors: the pointer and the hand
void cMouseCursor::CreateCursorScene()
{
	if (ToolSceneManager()->IsSceneCreated(g_MouseCursorSceneHash) != 0)
	{
		return;
	}
	m_pDisplayList = SeCreateNode<HUD::DisplayListNode>();
	m_pDisplayList->CreateDisplayList("CURSOR_OVERLAY", 0, 0);
	const unsigned int renderList = m_pDisplayList->m_renderList;
	ToolSceneManager()->CreateScene(g_MouseCursorSceneHash, true, renderList);
	if (m_shown == 0)
	{
		ToolSceneManager()->HideScene(g_MouseCursorSceneHash);
	}
	else
	{
		ToolSceneManager()->ShowScene(g_MouseCursorSceneHash);
	}
	AddCursor(kCursor_Pointer, Hash("CURSOR\\POINTER"), 0);
	AddCursor(kCursor_Hand, Hash("CURSOR\\HAND"), 0);
}

void cMouseMenuHelper::Start()
{
	m_pAreas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
}

void cMouseMenuHelper::Stop()
{
	m_pAreas = 0;
	m_pListener = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->SetCursor(cMouseCursor::kCursor_Pointer, cMouseCursor::kPriority_Default);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Hide();
	m_hovering = 0;
}

// the held word of one of a device's channels
unsigned int SlInputDevice::GetChannelHeld(unsigned int channel) const
{
	return m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_held;
}

// TouchArea

TouchArea::TouchArea(unsigned int objectHash, unsigned int id, unsigned int kind, unsigned int flags)
	: m_kind(kind), m_flags(flags), m_id(id)
{
	m_rect.m_objectHash = objectHash;
	m_transformA.ResetScale();
	m_transformB.ResetScale();
}

TouchArea::TouchArea(const TouchAreaRect& rect, const TouchAreaTransform& transformA, const TouchAreaTransform& transformB, unsigned int id,
	unsigned int kind, unsigned int flags)
	: m_kind(kind), m_flags(flags), m_id(id)
{
	m_rect = rect;
	m_transformA = transformA;
	m_transformB = transformB;
}

TouchArea::TouchArea()
	: m_kind(0), m_flags(0), m_id(0)
{
	m_rect.m_objectHash = 0;
	m_transformA.ResetScale();
	m_transformB.ResetScale();
}

// cMouseMenuHelper::UpdateArea: one area against the mouse (x, y across the screen, 0..1), the buttons gone down and
// up this frame, and whether the cursor shows (shown when the mouse is used). Areas of a scene object that should be
// visible (option 0x20000000) count only while it shows; an area of no object (-1) is everywhere. A left press on the
// area holds it; the release says released (on it), clicked (it was held there; a button area presses its button) or
// released outside. Rolling onto or off the area says so, and leaving the last of several hovered areas gives the
// hover back to another one; a held slider area (kind 2) reports its value (0..100). True when the listener was told.
int cMouseMenuHelper::UpdateArea(TouchArea* area, unsigned int index, float x, float y, unsigned int pressed, unsigned int released, int* cursorShown)
{
	float across = 0.0f;
	float down = 0.0f;
	int inside = area->IsPointInside(x, y, &across, &down);
	int told = 0;
	if ((area->m_flags & TouchArea::kFlag_OwnEdges) == 0)
	{
		if ((area->m_flags & TouchArea::kFlag_WhileShown) != 0)
		{
			const unsigned int objectHash = area->m_rect.m_objectHash;
			const CObjectEntry* const object = ToolSceneManager()->GetSumoObject(objectHash);
			if (object != 0 && object->m_shown == 0)
			{
				return 0;
			}
		}
		if (area->m_rect.m_objectHash == kNoObject)
		{
			inside = 1;
		}
	}
	if ((pressed & kMouse_Left) != 0 && (x != 0.0f && y != 0.0f && x != 1.0f && y != 1.0f))
	{
		if (*cursorShown == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Show();
			*cursorShown = 1;
		}
		if ((area->m_flags & TouchArea::kFlag_Held) == 0 && inside != 0)
		{
			area->m_flags |= TouchArea::kFlag_Held;
			if (area->m_kind != ::cTouchMenuArea::AreaType_Button && m_pListener != 0)
			{
				m_pListener->MouseMenu_AreaPressed(area->m_id);
				told = 1;
				if (m_pAreas == 0)
				{
					return told;
				}
			}
		}
	}
	else if ((released & kMouse_Left) != 0 && (x != 0.0f && y != 0.0f && x != 1.0f && y != 1.0f))
	{
		if (inside != 0 && area->m_kind != ::cTouchMenuArea::AreaType_Button && m_pListener != 0)
		{
			m_pListener->MouseMenu_AreaReleased(area->m_id);
			told = 1;
			if (m_pAreas == 0)
			{
				return told;
			}
		}
		if ((area->m_flags & TouchArea::kFlag_Held) != 0)
		{
			if (inside == 0)
			{
				if (m_pListener != 0)
				{
					m_pListener->MouseMenu_AreaReleasedOutside(area->m_id);
					told = 1;
					if (m_pAreas == 0)
					{
						return 1;
					}
				}
			}
			else if (area->m_kind == ::cTouchMenuArea::AreaType_Button)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, area->m_id);
				told = 1;
			}
			else if (m_pListener != 0)
			{
				m_pListener->MouseMenu_AreaClicked(area->m_id);
				told = 1;
				if (m_pAreas == 0)
				{
					return 1;
				}
			}
			area->m_flags &= ~TouchArea::kFlag_Held;
		}
	}
	const unsigned int hovered = area->m_flags & TouchArea::kFlag_Hovered;
	if (hovered != 0 && inside == 0 && *cursorShown != 0)
	{
		area->m_flags &= ~TouchArea::kFlag_Hovered;
		if (m_pListener != 0)
		{
			m_pListener->MouseMenu_AreaRollOff(area->m_id);
			if (m_pAreas == 0)
			{
				return told;
			}
		}
		if (m_hovering != 0 && --m_hovering != 0 && m_pListener != 0)
		{
			for (unsigned int i = 0; m_pAreas != 0 && i < m_pAreas->GetNumAreas(); ++i)
			{
				if (index != i)
				{
					const TouchArea* const other = m_pAreas->GetArea(i);
					if ((other->m_flags & TouchArea::kFlag_Hovered) != 0)
					{
						m_pListener->MouseMenu_AreaHover(other->m_id, 1);
						return told;
					}
				}
			}
		}
	}
	else if (hovered == 0 && inside != 0 && *cursorShown != 0)
	{
		++m_hovering;
		area->m_flags |= TouchArea::kFlag_Hovered;
		if (m_pListener != 0)
		{
			m_pListener->MouseMenu_AreaRollOver(area->m_id);
			if (m_pAreas == 0)
			{
				return told;
			}
		}
	}
	if (area->m_kind == ::cTouchMenuArea::AreaType_Slider && (area->m_flags & TouchArea::kFlag_Held) != 0 &&
		(m_pMouse->m_pPadChannels[m_pMouse->GetCleanedFocusChannelRead(kMouseChannel)].m_held & kMouse_Left) != 0)
	{
		if (across < 0.0f)
		{
			across = 0.0f;
		}
		else if (across > 1.0f)
		{
			across = 1.0f;
		}
		if (across >= 0.0f && across <= 1.0f)
		{
			across = across * 100.0f;
			if (m_pListener != 0)
			{
				m_pListener->MouseMenu_ValueChanged(area->m_id, static_cast<unsigned int>(across));
				told = 1;
				return told;
			}
		}
	}
	return told;
}

void cMouseMenuHelper::SetDefaultMouse()
{
	if (SlInput::m_Mouse != 0 && SlInput::m_Mouse->size() > 0)
	{
		m_pMouse = (*SlInput::m_Mouse)[0];
		m_hideCursor = 1;
		return;
	}
	m_pMouse = 0;
	m_hideCursor = 1;
}

// cMouseMenuHelper

cMouseMenuHelper::cMouseMenuHelper()
	: m_pListener(0), m_pAreas(0), m_pMouse(0), m_lastHeld(0), m_hovering(0), m_x(0.0f), m_y(0.0f), m_hideCursor(0)
{
	SlInputDevice* mouse = 0;
	if (SlInput::m_Mouse != 0 && SlInput::m_Mouse->size() > 0)
	{
		mouse = (*SlInput::m_Mouse)[0];
	}
	m_pMouse = mouse;
	m_hideCursor = 1;
}

// (an empty destructor)
cMouseMenuHelper::~cMouseMenuHelper()
{
}

// (an empty destructor)
TouchArea::~TouchArea()
{
}

// cMouseMenuHelper::Update: nothing while a pop-up or the fruit machine is up (unless forced), the application is not
// polling, the Steam overlay is up or a soft reset runs. Otherwise the mouse position (over the mouse's range) shows
// the cursor when it moved, then each area is updated against it and the left button's presses and releases until
// one tells the listener; areas of no object (everywhere) wait until the areas after them were tried. The cursor
// then shows the hover arrow over an area.
void cMouseMenuHelper::Update(unsigned int force)
{
	if (m_pMouse == 0 || m_pAreas == 0)
	{
		return;
	}
	if ((PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0 || cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive != 0) &&
		force == 0)
	{
		return;
	}
	if (SeApp::ms_pSingleton->m_platform.GetPollWithoutWait() == 0 || SumoPlatform::GetInstance()->m_pPlatform->m_overlayActive != 0 ||
		SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress() != 0)
	{
		return;
	}
	const unsigned int pressed = (m_pMouse->GetChannelHeld(kMouseChannel) ^ m_lastHeld) & m_pMouse->GetChannelHeld(kMouseChannel);
	const unsigned int released = (m_pMouse->GetChannelHeld(kMouseChannel) ^ m_lastHeld) & ~m_pMouse->GetChannelHeld(kMouseChannel);
	float x = 0.0f;
	float y = 0.0f;
	const float rangeY = SeWindowManager::ms_vcDimensions[1];
	const float rangeX = SeWindowManager::ms_vcDimensions[0];
	int cursorShown = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->m_shown;
	static_cast<SlMouse_Platform*>(m_pMouse)->GetPosition(kMouseChannel, &x, &y);
	x = x / rangeX;
	y = y / rangeY;
	SiffScreenFit::PointFromScreen(&x, &y);  // not in the original
	if (m_x != x || m_y != y)
	{
		m_x = x;
		m_y = y;
		if (cursorShown == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Show();
			cursorShown = 1;
		}
	}
	if (m_hideCursor != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Hide();
		m_hideCursor = 0;
		cursorShown = 0;
	}
	int told = 0;
	TouchArea* everywhere = 0;
	for (unsigned int i = 0; (m_pAreas != 0 && i < m_pAreas->GetNumAreas()) || everywhere != 0; ++i)
	{
		if (i >= m_pAreas->GetNumAreas() && everywhere != 0)
		{
			if (told == 0)
			{
				UpdateArea(everywhere, i, x, y, pressed, released, &cursorShown);
			}
			everywhere = 0;
		}
		else if (i < m_pAreas->GetNumAreas())
		{
			TouchArea* const area = m_pAreas->GetArea(i);
			if ((area->m_flags & TouchArea::kFlag_OwnEdges) == 0 && area->m_rect.m_objectHash == kNoObject)
			{
				everywhere = area;
			}
			else
			{
				told = told != 0 || UpdateArea(area, i, x, y, pressed, released, &cursorShown) != 0;
			}
		}
	}
	if (cursorShown != 0)
	{
		if (m_hovering != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->SetCursor(cMouseCursor::kCursor_Hand, cMouseCursor::kPriority_Hover);
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->SetCursor(cMouseCursor::kCursor_Pointer, cMouseCursor::kPriority_Default);
		}
	}
	m_lastHeld = m_pMouse->GetChannelHeld(kMouseChannel);
}

// an area with its own edges (option 0x40000000) takes the point through its first
// transform and tests it against them; otherwise the area is its scene object, whose top-left and bottom-right
// corners go through the scene's screen transform, and the object itself says whether the transformed point is on
// it. The point's place across and down the area is written when asked for.
int TouchArea::IsPointInside(float x, float y, float* across, float* down)
{
	if ((m_flags & TouchArea::kFlag_OwnEdges) != 0)
	{
		float areaX;
		float areaY;
		areaY = m_transformA.m_matrix[3] * x + m_transformA.m_matrix[4] * y + m_transformA.m_matrix[5];
		areaX = m_transformA.m_matrix[0] * x + m_transformA.m_matrix[1] * y + m_transformA.m_matrix[2];
		if (across != 0)
		{
			*across = (areaX - m_rect.m_left) / (m_rect.m_right - m_rect.m_left);
		}
		if (down != 0)
		{
			*down = (areaY - m_rect.m_top) / (m_rect.m_bottom - m_rect.m_top);
		}
		return m_rect.m_left <= areaX && areaX <= m_rect.m_right && m_rect.m_top <= areaY && areaY <= m_rect.m_bottom;
	}
	const CObjectEntry* const object = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(m_rect.m_objectHash);
	if (object == 0)
	{
		return 0;
	}
	float corners[8];
	object->GetCornerVerts(corners);
	const SiffTransform& screen = object->m_pScene->m_transforms[kScreenTransform];
	float leftX;
	float topY;
	float rightX;
	float bottomY;
	topY = screen.m_matrix[3] * corners[0] + screen.m_matrix[4] * corners[1] + screen.m_matrix[5];
	leftX = screen.m_matrix[0] * corners[0] + screen.m_matrix[1] * corners[1] + screen.m_matrix[2];
	bottomY = screen.m_matrix[3] * corners[2] + screen.m_matrix[4] * corners[5] + screen.m_matrix[5];
	rightX = screen.m_matrix[0] * corners[2] + screen.m_matrix[1] * corners[5] + screen.m_matrix[2];
	if (across != 0)
	{
		const float offsetX = x - leftX;
		*across = offsetX / (rightX - leftX);
	}
	if (down != 0)
	{
		const float offsetY = y - topY;
		*down = offsetY / (bottomY - topY);
	}
	float objectX;
	float objectY;
	objectY = screen.m_matrix[3] * x + screen.m_matrix[4] * y + screen.m_matrix[5];
	objectX = screen.m_matrix[0] * x + screen.m_matrix[1] * y + screen.m_matrix[2];
	return object->IsPointInsideObject(objectX, objectY) != 0;
}

// cTouchAreaList

unsigned int cTouchAreaList::GetNumAreas() const
{
	return m_count;
}

void cTouchAreaList::ResetAreaStates()
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		GetArea(i)->ResetState();
	}
}

TouchArea* cTouchAreaList::GetArea(unsigned int index)
{
	return &m_areas[index];
}

cTouchAreaList::cTouchAreaList()
	: m_count(0)
{
	ResetAreaStates();
}

int cTouchAreaList::AddArea(unsigned int hash, unsigned int id, unsigned int kind, unsigned int flags)
{
	if (m_count >= kMaxAreas)
	{
		return 0;
	}
	m_areas[m_count] = TouchArea(hash, id, kind, flags);
	++m_count;
	return 1;
}

int cTouchAreaList::AddArea(const TouchAreaRect& rect, const TouchAreaTransform& transformA, const TouchAreaTransform& transformB, unsigned int id,
	unsigned int kind, unsigned int flags)
{
	if (m_count < kMaxAreas)
	{
		m_areas[m_count] = TouchArea(rect, transformA, transformB, id, kind, flags);
		++m_count;
		return 1;
	}
	return 0;
}

// areas for objects named by a format with a number (ids first id .. first id + count - 1)
int cTouchAreaList::AddAreas(char* format, unsigned int firstId, unsigned int firstNumber, ::cTouchMenuArea::AreaType kind, unsigned int count,
	unsigned int flags)
{
	char name[256];
	int added = 1;
	const int numberOffset = static_cast<int>(firstNumber - firstId);
	for (unsigned int i = 0; i < count; ++i)
	{
		sprintf_s(name, sizeof(name), format, numberOffset + firstId);
		const unsigned int hash = Hash(name);
		added &= AddArea(hash, firstId, static_cast<unsigned int>(kind), flags);
		++firstId;
	}
	return added;
}

void cTouchAreaList::Clear()
{
	ResetAreaStates();
	m_count = 0;
}
