#include "ControlScheme.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlTouchPad.h"
#include "User.h"
#include "SlInput/Common/SlTouchPad.inl"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlKeyboard.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "World.h"
#include "ToolSceneManager.h"
#include "HUDManager.h"
#include "HUDInstance.h"
#include "HUDObjectNames.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <new>
#include <string.h>
#include <float.h>

// The control scheme lists: six, made on first use, two per layout (index >> 1: the standard
// controls, then the two alternative ones; index & 1: the advanced controls flag). A pad's list
// is picked by the pad's advanced controls flag and, when the racer has a user, the user's active
// alternative layout. Each list holds three schemes (and a fourth the list's constructor leaves
// alone).
// A control scheme maps each control function to an input in two tables. A function's amount is
// the first table's input plus the second's (each inverted as asked), clamped to [0 or -1, 1] when
// the first entry says so, else only kept from going below 0. The touch controls among the
// mappings follow the scheme's two touch trackers: the four camera functions (0x2A .. 0x2D) the
// touch that started furthest right, the rest the one furthest left.
// The templates the three schemes of a list are filled from.

namespace
{
	// the lists set up so far
	ControlSchemeList* s_setUpLists[6];  // 0x00BE2768

	// Guessed: the names.
	enum
	{
		kAxis_Horizontal = 1,
		kAxis_Vertical = 2
	};
}

ControlMappingTemplate Default_Control_Config[14] =
{
	{ eControlFunction_Accelerate,{ ControlInputChannel(0x10, eControlType_Analog, 0), ControlInputChannel(0x4000) } },
	{ eControlFunction_Drift,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_Brake,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_Reverse,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_LookBack,{ ControlInputChannel(0x20), ControlInputChannel(0x10) } },
	{ eControlFunction_UseWeapon,{ ControlInputChannel(0x10), ControlInputChannel(0x20) } },
	{ eControlFunction_StuntUp,{ ControlInputChannel(0x1, eControlType_Analog, 0), ControlInputChannel(0x1, eControlType_Analog, 0) } },
	{ eControlFunction_StuntDown,{ ControlInputChannel(0x1, eControlType_Analog, 1), ControlInputChannel(0x1, eControlType_Analog, 1) } },
	{ eControlFunction_Share,{ ControlInputChannel(0x80), ControlInputChannel(0x80) } },
	{ eControlFunction_StuntLeft,{ ControlInputChannel(0x3, eControlType_Analog, 1), ControlInputChannel(0x3, eControlType_Analog, 1) } },
	{ eControlFunction_StuntRight,{ ControlInputChannel(0x3, eControlType_Analog, 0), ControlInputChannel(0x3, eControlType_Analog, 0) } },
	{ eControlFunction_StuntBack,{ ControlInputChannel(0x4, eControlType_Analog, 0), ControlInputChannel(0x4, eControlType_Analog, 0) } },
	{ eControlFunction_StuntForward,{ ControlInputChannel(0x4, eControlType_Analog, 1), ControlInputChannel(0x4, eControlType_Analog, 1) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B7E3E8

// Two more default templates no code reads (they sit with their own initializers between the default
// and the alternative ones). The second is the default one with the second style's functions 13 and 38
// the same as the first style's; the third binds the first style's pedals and functions 1, 13 and 38
// to other inputs and has no function 54 line.
ControlMappingTemplate g_ControlMappings_Default2[14] =
{
	{ eControlFunction_Accelerate,{ ControlInputChannel(0x10, eControlType_Analog, 0), ControlInputChannel(0x4000) } },
	{ eControlFunction_Drift,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_Brake,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_Reverse,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x1000) } },
	{ eControlFunction_LookBack,{ ControlInputChannel(0x20), ControlInputChannel(0x20) } },
	{ eControlFunction_UseWeapon,{ ControlInputChannel(0x10), ControlInputChannel(0x10) } },
	{ eControlFunction_StuntUp,{ ControlInputChannel(0x1, eControlType_Analog, 0), ControlInputChannel(0x1, eControlType_Analog, 0) } },
	{ eControlFunction_StuntDown,{ ControlInputChannel(0x1, eControlType_Analog, 1), ControlInputChannel(0x1, eControlType_Analog, 1) } },
	{ eControlFunction_Share,{ ControlInputChannel(0x80), ControlInputChannel(0x80) } },
	{ eControlFunction_StuntLeft,{ ControlInputChannel(0x3, eControlType_Analog, 1), ControlInputChannel(0x3, eControlType_Analog, 1) } },
	{ eControlFunction_StuntRight,{ ControlInputChannel(0x3, eControlType_Analog, 0), ControlInputChannel(0x3, eControlType_Analog, 0) } },
	{ eControlFunction_StuntBack,{ ControlInputChannel(0x4, eControlType_Analog, 0), ControlInputChannel(0x4, eControlType_Analog, 0) } },
	{ eControlFunction_StuntForward,{ ControlInputChannel(0x4, eControlType_Analog, 1), ControlInputChannel(0x4, eControlType_Analog, 1) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B7F3E0

ControlMappingTemplate g_ControlMappings_Default3[13] =
{
	{ eControlFunction_Accelerate,{ ControlInputChannel(0x4000), ControlInputChannel(0x10) } },
	{ eControlFunction_Drift,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x4000) } },
	{ eControlFunction_Brake,{ ControlInputChannel(0x1000), ControlInputChannel(0x4000) } },
	{ eControlFunction_Reverse,{ ControlInputChannel(0xE, eControlType_Analog, 0), ControlInputChannel(0x4000) } },
	{ eControlFunction_LookBack,{ ControlInputChannel(0x20), ControlInputChannel(0x80) } },
	{ eControlFunction_UseWeapon,{ ControlInputChannel(0x10), ControlInputChannel(0x1000) } },
	{ eControlFunction_StuntUp,{ ControlInputChannel(0x1, eControlType_Analog, 0), ControlInputChannel(0x1, eControlType_Analog, 0) } },
	{ eControlFunction_StuntDown,{ ControlInputChannel(0x1, eControlType_Analog, 1), ControlInputChannel(0x1, eControlType_Analog, 1) } },
	{ eControlFunction_StuntLeft,{ ControlInputChannel(0x3, eControlType_Analog, 1), ControlInputChannel(0x3, eControlType_Analog, 1) } },
	{ eControlFunction_StuntRight,{ ControlInputChannel(0x3, eControlType_Analog, 0), ControlInputChannel(0x3, eControlType_Analog, 0) } },
	{ eControlFunction_StuntBack,{ ControlInputChannel(0x4, eControlType_Analog, 0), ControlInputChannel(0x4, eControlType_Analog, 0) } },
	{ eControlFunction_StuntForward,{ ControlInputChannel(0x4, eControlType_Analog, 1), ControlInputChannel(0x4, eControlType_Analog, 1) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B803D8

ControlMappingTemplate g_ControlMappings_AltControl2[19] =
{
	{ eControlFunction_Pause,{ ControlInputChannel(ControlTouchButton(530, 162, 161)) } },
	{ eControlFunction_SteerRight,{ ControlInputChannel(ControlTouchSlider(536, 537, 166, 165, kAxis_Horizontal), 1) } },
	{ eControlFunction_SteerLeft,{ ControlInputChannel(ControlTouchSlider(536, 537, 0, 0, kAxis_Horizontal), 0) } },
	{ eControlFunction_FlyUp,{ ControlInputChannel(ControlTouchSlider(536, 537, 0, 0, kAxis_Vertical), 0) } },
	{ eControlFunction_FlyDown,{ ControlInputChannel(ControlTouchSlider(536, 537, 0, 0, kAxis_Vertical), 1) } },
	{ eControlFunction_Drift,{ ControlInputChannel(ControlTouchButton(527, 160, 159)) } },
	{ eControlFunction_Brake,{ ControlInputChannel(ControlTouchButton(527, 160, 159)) } },
	{ eControlFunction_LookBack,{ ControlInputChannel(ControlTouchButton(533, 164, 163)) } },
	{ eControlFunction_UseWeapon,{ ControlInputChannel(ControlTouchButton(545, 170, 169)) } },
	{ eControlFunction_StuntUp,{ ControlInputChannel(ControlTouchSlider(536, 537, 0, 0, kAxis_Vertical), 0) } },
	{ eControlFunction_StuntDown,{ ControlInputChannel(ControlTouchSlider(536, 537, 0, 0, kAxis_Vertical), 1) } },
	{ eControlFunction_StuntLeft,{ ControlInputChannel(ControlTouchDial(542, 168, 167, kPi, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntRight,{ ControlInputChannel(ControlTouchDial(542, 168, 167, 0.0f, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntBack,{ ControlInputChannel(ControlTouchDial(542, 168, 167, -kHalfPi, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntForward,{ ControlInputChannel(ControlTouchDial(542, 168, 167, kHalfPi, kQuarterPi, 0.75f)) } },
	{ 48,{ ControlInputChannel(0x20000, eControlType_Touch, 0) } },
	{ 49,{ ControlInputChannel(0x0, eControlType_Touch, 0) } },
	{ 50,{ ControlInputChannel(0x10000, eControlType_Touch, 0) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B812B0

ControlMappingTemplate g_ControlMappings_AltControl1[20] =
{
	{ eControlFunction_Pause,{ ControlInputChannel(ControlTouchButton(530, 162, 161)) } },
	{ eControlFunction_MotionRight,{ ControlInputChannel(0x18, eControlType_Analog, 0) } },
	{ eControlFunction_MotionLeft,{ ControlInputChannel(0x18, eControlType_Analog, 1) } },
	{ eControlFunction_MotionForward,{ ControlInputChannel(0x17, eControlType_Analog, 0) } },
	{ eControlFunction_MotionBack,{ ControlInputChannel(0x17, eControlType_Analog, 1) } },
	{ eControlFunction_Drift,{ ControlInputChannel(ControlTouchButton(527, 160, 159)) } },
	{ eControlFunction_Brake,{ ControlInputChannel(ControlTouchButton(527, 160, 159)) } },
	{ eControlFunction_LookBack,{ ControlInputChannel(ControlTouchButton(533, 164, 163)) } },
	{ eControlFunction_UseWeapon,{ ControlInputChannel(ControlTouchButton(551, 174, 173)) } },
	{ eControlFunction_UseWeapon2,{ ControlInputChannel(ControlTouchButton(548, 172, 171)) } },
	{ eControlFunction_StuntUp,{ ControlInputChannel(ControlTouchButton(551, 174, 173)) } },
	{ eControlFunction_StuntDown,{ ControlInputChannel(ControlTouchButton(548, 172, 171)) } },
	{ eControlFunction_StuntLeft,{ ControlInputChannel(ControlTouchDial(542, 168, 167, kPi, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntRight,{ ControlInputChannel(ControlTouchDial(542, 168, 167, 0.0f, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntBack,{ ControlInputChannel(ControlTouchDial(542, 168, 167, -kHalfPi, kQuarterPi, 0.75f)) } },
	{ eControlFunction_StuntForward,{ ControlInputChannel(ControlTouchDial(542, 168, 167, kHalfPi, kQuarterPi, 0.75f)) } },
	{ 48,{ ControlInputChannel(0x20000, eControlType_Touch, 0) } },
	{ 49,{ ControlInputChannel(0x0, eControlType_Touch, 0) } },
	{ 50,{ ControlInputChannel(0x10000, eControlType_Touch, 0) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B82860

ControlMappingTemplate Common_Control_Config[23] =
{
	{ eControlFunction_Pause,{ ControlInputChannel(0x400) } },
	{ eControlFunction_SteerRight,{ ControlInputChannel(0x0, eControlType_Analog, 1) } },
	{ eControlFunction_SteerLeft,{ ControlInputChannel(0x0, eControlType_Analog, 0) } },
	{ eControlFunction_FlyUp,{ ControlInputChannel(0x1, eControlType_Analog, 1) } },
	{ eControlFunction_FlyDown,{ ControlInputChannel(0x1, eControlType_Analog, 0) } },
	{ eControlFunction_SteerRight2,{ ControlInputChannel(0x4) } },
	{ eControlFunction_SteerLeft2,{ ControlInputChannel(0x8) } },
	{ eControlFunction_FlyDown2,{ ControlInputChannel(0x1) } },
	{ eControlFunction_FlyUp2,{ ControlInputChannel(0x2) } },
	{ eControlFunction_MotionRight,{ ControlInputChannel(0x18, eControlType_Analog, 0) } },
	{ eControlFunction_MotionLeft,{ ControlInputChannel(0x18, eControlType_Analog, 1) } },
	{ eControlFunction_MotionForward,{ ControlInputChannel(0x17, eControlType_Analog, 0) } },
	{ eControlFunction_MotionBack,{ ControlInputChannel(0x17, eControlType_Analog, 1) } },
	{ eControlFunction_DebugPlane,{ ControlInputChannel(0x4) } },
	{ eControlFunction_DebugBoat,{ ControlInputChannel(0x8) } },
	{ 16,{ ControlInputChannel(0x3, eControlType_Analog, 0) } },
	{ 17,{ ControlInputChannel(0x3, eControlType_Analog, 1) } },
	{ 18,{ ControlInputChannel(0x4, eControlType_Analog, 0) } },
	{ 19,{ ControlInputChannel(0x4, eControlType_Analog, 1) } },
	{ 48,{ ControlInputChannel(0x20000, eControlType_Touch, 0) } },
	{ 49,{ ControlInputChannel(0x0, eControlType_Touch, 0) } },
	{ 50,{ ControlInputChannel(0x10000, eControlType_Touch, 0) } },
	{ ControlMappingTable::kFunctionCount }
};  // 0x00B83F30

// The first scheme takes the style's controls and the common ones. The third starts as its copy with the
// directions read from the sticks; the second is a copy too, with the first axis on functions 30 and 31.
void ControlSchemeList::Init_GamePad(unsigned int style)
{
	ControlMappingTable& mappings = m_schemes[0].m_mappings;
	for (int i = 0; Default_Control_Config[i].m_function != ControlMappingTable::kFunctionCount; ++i)
	{
		mappings.m_entries[Default_Control_Config[i].m_function] = Default_Control_Config[i].m_mappings[style];
	}
	for (int i = 0; Common_Control_Config[i].m_function != ControlMappingTable::kFunctionCount; ++i)
	{
		mappings.m_entries[Common_Control_Config[i].m_function] = Common_Control_Config[i].m_mappings[0];
	}
	ControlMappingTable& third = m_schemes[2].m_mappings;
	memcpy(&third, &mappings, sizeof(ControlMappingTable));
	third.m_entries[eControlFunction_SteerRight2] = ControlInputChannel(4);
	third.m_entries[eControlFunction_SteerLeft2] = ControlInputChannel(8);
	third.m_entries[eControlFunction_FlyUp] = ControlInputChannel(1, eControlType_Analog, 1);
	third.m_entries[eControlFunction_FlyDown] = ControlInputChannel(1, eControlType_Analog, 0);
	third.m_entries[eControlFunction_MotionForward] = ControlInputChannel(0x17, eControlType_Analog, 0);
	third.m_entries[eControlFunction_MotionBack] = ControlInputChannel(0x17, eControlType_Analog, 1);
	ControlMappingTable& second = m_schemes[1].m_mappings;
	memcpy(&second, &mappings, sizeof(ControlMappingTable));
	second.m_entries[eControlFunction_FlyUp] = ControlInputChannel(1, eControlType_Analog, 1);
	second.m_entries[eControlFunction_FlyDown] = ControlInputChannel(1, eControlType_Analog, 0);
}

// The touch controls replace the defaults in all the schemes.
void ControlSchemeList::SetAltControl1Mappings()
{
	Init_GamePad(0);
	ControlMappingTable& mappings = m_schemes[0].m_mappings;
	for (int i = 0; g_ControlMappings_AltControl1[i].m_function != ControlMappingTable::kFunctionCount; ++i)
	{
		mappings.m_entries[g_ControlMappings_AltControl1[i].m_function] = g_ControlMappings_AltControl1[i].m_mappings[0];
	}
	memcpy(&m_schemes[2].m_mappings, &mappings, sizeof(ControlMappingTable));
	memcpy(&m_schemes[1].m_mappings, &mappings, sizeof(ControlMappingTable));
}

void ControlSchemeList::SetAltControl2Mappings()
{
	Init_GamePad(0);
	ControlMappingTable& mappings = m_schemes[0].m_mappings;
	for (int i = 0; g_ControlMappings_AltControl2[i].m_function != ControlMappingTable::kFunctionCount; ++i)
	{
		mappings.m_entries[g_ControlMappings_AltControl2[i].m_function] = g_ControlMappings_AltControl2[i].m_mappings[0];
	}
	memcpy(&m_schemes[2].m_mappings, &mappings, sizeof(ControlMappingTable));
	memcpy(&m_schemes[1].m_mappings, &mappings, sizeof(ControlMappingTable));
}

// A button is pressed by the first touch of the type's kind that has got far enough and began
// inside it: its rectangle, or a shown model. Only a model's press starts the press effect; without
// one the idle effect plays.
static float ControlTouchButton_Read(const ControlTouchButton* button, const SlTouchPad* pad, int type)
{
	float result = 0.0f;
	bool pressed = false;
	int count = 0;
	switch (type)
	{
	case eControlButtonType_Pressed:
		count = pad->m_eventCounts[kList_Active];
		break;
	case eControlButtonType_Down:
		count = pad->m_eventCounts[kList_Moved];
		break;
	case eControlButtonType_Released:
		count = pad->m_eventCounts[kList_Ended];
		break;
	}
	for (int i = 0; i < count; ++i)
	{
		unsigned short id = 0;
		switch (type)
		{
		case eControlButtonType_Pressed:
			id = pad->GetDragRange(i);
			break;
		case eControlButtonType_Down:
			id = pad->GetMovedRange(i);
			break;
		case eControlButtonType_Released:
			id = pad->GetEndedRange(i);
			break;
		}
		const SlTouch* const touch = pad->GetTouch(id, 1);
		if (touch == 0 || touch->m_touchState < button->m_minTouchState)
		{
			continue;
		}
		if (button->m_shape == eTouchShape_Rect)
		{
			if (touch->m_startX >= button->m_left && touch->m_startX <= button->m_right && touch->m_startY >= button->m_top && touch->m_startY <= button->m_bottom)
			{
				result = 1.0f;
				break;
			}
		}
		else if (button->m_shape == eTouchShape_Model && RaceHandler::m_pWorld != 0)
		{
			HUD::HUDManager* const manager = RaceHandler::m_pWorld->m_pHUDManager;
			const unsigned int hash = g_HUDObjectNames[button->m_model].m_hashes[0];
			const CObjectEntry* const object = ToolSceneManager()->GetSumoObject(hash);
			if (object != 0 && object->m_shown != 0
				&& object->IsPointInsideObject(touch->m_startX / 1000.0f,
					touch->m_startY / 1000.0f - (object->m_pScene->m_transforms[3].m_matrix[4] - 1.0f) * 0.5f *
					object->m_pScene->m_transforms[2].m_matrix[4]))
			{
				pressed = true;
				if (manager->m_instances[0] != 0 && button->m_pressEffect != 0)
				{
					manager->m_instances[0]->HandleMessage(static_cast<HUD::MsgID>(button->m_pressEffect), 0, 0);
				}
				result = 1.0f;
				break;
			}
		}
	}
	if (button->m_idleEffect != 0 && !pressed)
	{
		if (RaceHandler::m_pWorld->m_pHUDManager->m_instances[0] != 0 && button->m_idleEffect != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->m_instances[0]->HandleMessage(static_cast<HUD::MsgID>(button->m_idleEffect), 0, 0);
		}
	}
	return result;
}

// A dial is on while a touch that began on its model has been dragged far enough, relative to the
// distance from where it began to the model's far corner, in about the dial's direction.
static float ControlTouchDial_Read(const ControlTouchDial* control, const SlSingleTouchTracker* tracker)
{
	HUD::HUDInstance* const hud = RaceHandler::m_pWorld->m_pHUDManager->m_instances[0];
	if ((tracker->m_events & SlSingleTouchTracker::kEvent_Dragging) == 0)
	{
		if (hud != 0 && control->m_idleEffect != 0)
		{
			hud->HandleMessage(static_cast<HUD::MsgID>(control->m_idleEffect), 0, 0);
		}
		return 0.0f;
	}
	const float startX = tracker->m_startX;
	float startY = tracker->m_startY;
	const float x = tracker->m_dragX;
	float y = tracker->m_dragY;
	const unsigned int hash = g_HUDObjectNames[control->m_model].m_hashes[0];
	CObjectEntry* const object = ToolSceneManager()->GetSumoObject(hash);
	if (object == 0)
	{
		return 0.0f;
	}
	const float shift = (object->m_pScene->m_transforms[3].m_matrix[4] - 1.0f) * 0.5f * object->m_pScene->m_transforms[2].m_matrix[4] * 1000.0f;
	startY -= shift;
	y -= shift;
	float corners[8];
	object->GetCornerVerts(corners);
	if (!object->IsPointInsideObject(startX / 1000.0f, startY / 1000.0f))
	{
		return 0.0f;
	}
	const float width = corners[2] * 1000.0f - startX;
	const float height = static_cast<float>(corners[5] - (object->m_pScene->m_transforms[3].m_matrix[4] - 1.0f) * 0.5f *
		object->m_pScene->m_transforms[2].m_matrix[4]) * 1000.0f - startY;
	if (hud != 0 && control->m_pressEffect != 0)
	{
		hud->HandleMessage(static_cast<HUD::MsgID>(control->m_pressEffect), 0, 0);
	}
	const float dragX = (x - startX) / ((width + startX) - startX);
	const float dragY = (y - startY) / ((height + startY) - startY);
	const float distance = sqrtf(dragX * dragX + dragY * dragY);
	if (control->m_minDistance < distance)
	{
		float cosine = dragX / distance;
		const float sign = dragY < 0.0f ? -1.0f : 1.0f;
		if (cosine < -1.0f)
		{
			cosine = -1.0f;
		}
		else if (cosine > 1.0f)
		{
			cosine = 1.0f;
		}
		const float angle = acosf(cosine) * sign;
		return fabsf(angle - control->m_angle) < control->m_angleRange ? 1.0f : 0.0f;
	}
	return 0.0f;
}

// A slider follows a touch that began in its start area, across its range: the value on both axes
// runs from the minimum to the maximum, kept inside the unit circle, and the slider's axis picks one.
static float ControlTouchSlider_Read(const ControlTouchSlider* control, const SlSingleTouchTracker* tracker)
{
	HUD::HUDInstance* const hud = RaceHandler::m_pWorld->m_pHUDManager->m_instances[0];
	if ((tracker->m_events & SlSingleTouchTracker::kEvent_Dragging) == 0)
	{
		if (hud != 0 && control->m_idleEffect != 0)
		{
			hud->HandleMessage(static_cast<HUD::MsgID>(control->m_idleEffect), 0, 0);
		}
		return 0.0f;
	}
	const float startX = tracker->m_startX;
	float startY = tracker->m_startY;
	float x = tracker->m_dragX;
	float y = tracker->m_dragY;
	float left = 0.0f;
	float top = 0.0f;
	float width = 0.0f;
	float height = 0.0f;
	int active = 0;
	if (control->m_shape == eTouchShape_Rect)
	{
		if (startX >= control->m_startLeft && startX <= control->m_startRight && startY >= control->m_startTop && startY <= control->m_startBottom)
		{
			left = control->m_left;
			top = control->m_top;
			width = control->m_right - control->m_left;
			height = control->m_bottom - control->m_top;
			active = 1;
		}
		if (x < control->m_left)
		{
			x = control->m_left;
		}
		else if (control->m_right < x)
		{
			x = control->m_right;
		}
		if (y < control->m_top)
		{
			y = control->m_top;
		}
		else if (control->m_bottom < y)
		{
			y = control->m_bottom;
		}
	}
	else if (control->m_shape == eTouchShape_Model)
	{
		const unsigned int hash = g_HUDObjectNames[control->m_startModel].m_hashes[0];
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(hash);
		if (object != 0)
		{
			startY -= (object->m_pScene->m_transforms[3].m_matrix[4] - 1.0f) * 0.5f * object->m_pScene->m_transforms[2].m_matrix[4] * 1000.0f;
			y -= (object->m_pScene->m_transforms[3].m_matrix[4] - 1.0f) * 0.5f * object->m_pScene->m_transforms[2].m_matrix[4] * 1000.0f;
			float corners[8];
			object->GetCornerVerts(corners);
			if (startX / 1000.0f >= corners[0] && startX / 1000.0f <= corners[2])
			{
				if (startY / 1000.0f >= corners[1] && startY / 1000.0f <= corners[5])
				{
					active = 1;
					if (HUD_GetSumoObject(0, control->m_model) != 0)
					{
						object->GetCornerVerts(corners);
						left = corners[0] * 1000.0f;
						top = corners[1] * 1000.0f;
						width = corners[2] * 1000.0f - left;
						height = corners[5] * 1000.0f - top;
						if (x < left)
						{
							x = left;
						}
						else if (left + width < x)
						{
							x = left + width;
						}
						if (y < top)
						{
							y = top;
						}
						else if (top + height < y)
						{
							y = top + height;
						}
					}
				}
			}
		}
	}
	if (!active)
	{
		if (hud != 0 && control->m_idleEffect != 0)
		{
			hud->HandleMessage(static_cast<HUD::MsgID>(control->m_idleEffect), 0, 0);
		}
		return 0.0f;
	}
	if (hud != 0 && control->m_pressEffect != 0)
	{
		hud->HandleMessage(static_cast<HUD::MsgID>(control->m_pressEffect), 0, 0);
	}
	const float right = width + left;
	if (x < left)
	{
		x = left;
	}
	else if (right < x)
	{
		x = right;
	}
	const float offsetX = x - left;
	const float ratioX = offsetX / (right - left);
	const float spanX = (control->m_maxValue - control->m_minValue) * ratioX;
	float valueX = spanX + control->m_minValue;
	const float bottom = height + top;
	if (y < top)
	{
		y = top;
	}
	else if (bottom < y)
	{
		y = bottom;
	}
	const float offsetY = y - top;
	const float ratioY = offsetY / (bottom - top);
	const float spanY = (control->m_maxValue - control->m_minValue) * ratioY;
	float valueY = spanY + control->m_minValue;
	const float length = sqrtf(valueX * valueX + valueY * valueY);
	if (length > 1.0f)
	{
		float cosine = valueX / length;
		const float sign = valueY < 0.0f ? -1.0f : 1.0f;
		if (cosine < -1.0f)
		{
			cosine = -1.0f;
		}
		else if (cosine > 1.0f)
		{
			cosine = 1.0f;
		}
		const float angle = acosf(cosine) * sign;
		valueX = cosf(angle);
		valueY = sinf(angle);
	}
	return control->m_axis != kAxis_Vertical ? valueX : valueY;
}

ControlMappingTable::ControlMappingTable()
{
}

// One mapping's input, by its kind: 1 a gamepad's analog value; 2 a coordinate of a touch, or
// whether there is one (the input's bytes: pad, touch, axis); 3-5 a touch control; else a button on
// a gamepad or a key on a keyboard, 1 or 0. The source is the mapping's own part for the kind.
static float ControlInputChannel_ReadInput(const void* source, eControlType kind, eControlButtonType type, SlInputDevice* device,
	const SlSingleTouchTracker* tracker)
{
	const unsigned int input = *static_cast<const unsigned int*>(source);
	int down = 0;
	switch (kind)
	{
	case eControlType_Analog:
		return device->GetType() == SlInputDeviceType_Gamepad ? static_cast<SlGamepad*>(device)->GetAnalogValue(0, input) : 0.0f;
	case eControlType_Touch:
	{
		if (device->GetType() != SlInputDeviceType_Gamepad)
		{
			return 0.0f;
		}
		const unsigned int axis = (input >> 16) & 0xFF;
		const unsigned int index = (input >> 8) & 0xFF;
		SlGamepadVirtual_Platform* const gamepad = static_cast<SlGamepadVirtual_Platform*>(device);
		const int padIndex = static_cast<int>(input & 0xFF);
		const SlTouchPad* const pad = padIndex < gamepad->m_touchConnected ? gamepad->GetTouchPad(padIndex) : 0;
		if (pad == 0)
		{
			return 0.0f;
		}
		const SlTouch* const touch = pad->GetTouch(pad->GetMovedRange(index), 0);
		if (axis == 0)
		{
			return touch != 0 ? touch->m_x : 0.0f;
		}
		if (axis == 1)
		{
			return touch != 0 ? touch->m_y : 0.0f;
		}
		if (axis != 2)
		{
			return 0.0f;
		}
		const SlTouch* event = 0;
		switch (type)
		{
		case eControlButtonType_Pressed:
			event = pad->GetTouch(pad->GetDragRange(index), 0);
			break;
		case eControlButtonType_Down:
			event = pad->GetTouch(pad->GetMovedRange(index), 0);
			break;
		case eControlButtonType_Released:
			event = pad->GetTouch(pad->GetEndedRange(index), 0);
			break;
		}
		return event != 0 ? 1.0f : 0.0f;
	}
	case eControlType_TouchButton:
	{
		if (device->GetType() != SlInputDeviceType_Gamepad)
		{
			return 0.0f;
		}
		const ControlTouchButton* const button = static_cast<const ControlTouchButton*>(source);
		SlGamepadVirtual_Platform* const gamepad = static_cast<SlGamepadVirtual_Platform*>(device);
		const SlTouchPad* const pad = gamepad->m_touchConnected > button->m_pad ? gamepad->GetTouchPad(button->m_pad) : 0;
		return pad != 0 ? ControlTouchButton_Read(button, pad, type) : 0.0f;
	}
	case eControlType_TouchSlider:
	{
		const ControlTouchSlider* const control = static_cast<const ControlTouchSlider*>(source);
		if (device->GetType() != SlInputDeviceType_Gamepad || static_cast<SlGamepadVirtual_Platform*>(device)->m_touchConnected <= control->m_pad ||
			static_cast<SlGamepadVirtual_Platform*>(device)->GetTouchPad(control->m_pad) == 0)
		{
			return 0.0f;
		}
		return ControlTouchSlider_Read(control, tracker);
	}
	case eControlType_TouchDial:
	{
		const ControlTouchDial* const control = static_cast<const ControlTouchDial*>(source);
		if (device->GetType() != SlInputDeviceType_Gamepad || static_cast<SlGamepadVirtual_Platform*>(device)->m_touchConnected <= control->m_pad ||
			static_cast<SlGamepadVirtual_Platform*>(device)->GetTouchPad(control->m_pad) == 0)
		{
			return 0.0f;
		}
		return ControlTouchDial_Read(control, tracker);
	}
	}
	if (device->GetType() == SlInputDeviceType_Gamepad)
	{
		switch (type)
		{
		case eControlButtonType_Pressed:
			down = device->IsChannelPressed(0, input);
			break;
		case eControlButtonType_Down:
			down = device->IsChannelDown(0, input);
			break;
		case eControlButtonType_Released:
			down = device->IsChannelReleased(0, input);
			break;
		}
	}
	else if (device->GetType() == SlInputDeviceType_Keyboard)
	{
		SlKeyboard* const keyboard = static_cast<SlKeyboard*>(device);
		switch (type)
		{
		case eControlButtonType_Pressed:
			down = keyboard->GetKeyPressed(0, input);
			break;
		case eControlButtonType_Down:
			down = keyboard->GetKeyWord(0, input);
			break;
		case eControlButtonType_Released:
			down = keyboard->GetKeyReleased(0, input & 0xFF);
			break;
		}
	}
	return down != 0 ? 1.0f : 0.0f;
}

static float ControlScheme_GetFunctionAmount(int function, const ControlMappingTable* mappings, const ControlMappingTable* secondMappings,
	const SlSingleTouchTracker* tracker, SlInputDevice* device, eControlButtonType type)
{
	const ControlInputChannel& mapping = mappings->m_entries[function];
	float value = 0.0f;
	if (mapping.m_input != -1)
	{
		const void* source = &mapping;
		switch (mapping.m_kind)
		{
		case eControlType_TouchButton:
			source = &mapping.m_button;
			break;
		case eControlType_TouchSlider:
			source = &mapping.m_slider;
			break;
		case eControlType_TouchDial:
			source = &mapping.m_dial;
			break;
		}
		value = ControlInputChannel_ReadInput(source, mapping.m_kind, type, device, tracker);
	}
	if (mapping.m_inverted != 0)
	{
		value = -value;
	}
	if (secondMappings != 0 && secondMappings->m_entries[function].m_input != -1)
	{
		const ControlInputChannel& second = secondMappings->m_entries[function];
		float secondValue;
		{
			const void* source = &second;
			switch (second.m_kind)
			{
			case eControlType_TouchButton:
				source = &second.m_button;
				break;
			case eControlType_TouchSlider:
				source = &second.m_slider;
				break;
			case eControlType_TouchDial:
				source = &second.m_dial;
				break;
			}
			secondValue = ControlInputChannel_ReadInput(source, second.m_kind, type, device, tracker);
		}
		if (second.m_inverted != 0)
		{
			secondValue = -secondValue;
		}
		value += secondValue;
	}
	const bool allowNegative = mapping.m_allowNegative != 0;
	if (mapping.m_clamped == 0)
	{
		return value < 0.0f && !allowNegative ? 0.0f : value;
	}
	const float lowest = allowNegative ? -1.0f : 0.0f;
	if (value < lowest)
	{
		return lowest;
	}
	return 1.0f < value ? 1.0f : value;
}

float ControlScheme::GetInputAmount(eControlFunction function, SlInputDevice* device, eControlButtonType type, unsigned int) const
{
	if (device == 0)
	{
		return 0.0f;
	}
	const bool camera = function == 42 || function == 43 || function == 44 || function == 45;
	const SlSingleTouchTracker* const tracker = camera ? &m_cameraTracker : &m_tracker;
	return ControlScheme_GetFunctionAmount(function, &m_mappings, &m_secondMappings, tracker, device, type);
}

void ControlScheme::UpdateTouchTrackers(SlGamepad* pad)
{
	if (pad->GetType() != SlInputDeviceType_Gamepad || pad->m_touchConnected == 0)
	{
		return;
	}
	SlTouchPad* const touchPad = pad->m_pTouchPads[0];
	if (touchPad == 0)
	{
		return;
	}
	float left = FLT_MAX;
	float right = 0.0f;
	unsigned short leftId = 0xFFFF;
	unsigned short rightId = 0xFFFF;
	for (unsigned int i = 0; i < touchPad->m_eventCounts[3]; ++i)
	{
		const unsigned short id = touchPad->GetDragRange(i);
		const SlTouch* const touch = touchPad->GetTouch(id, 0);
		if (touch != 0)
		{
			if (touch->m_startX < left)
			{
				left = touch->m_startX;
				leftId = id;
			}
			if (touch->m_startX > right)
			{
				right = touch->m_startX;
				rightId = id;
			}
		}
	}
	if (m_leftTouchId != leftId)
	{
		m_tracker.Update(0, 0);
		m_tracker.Update(touchPad, leftId);
		m_leftTouchId = leftId;
	}
	else
	{
		m_tracker.Update(touchPad, leftId);
	}
	if (m_rightTouchId != rightId)
	{
		m_cameraTracker.Update(0, 0);
		m_cameraTracker.Update(touchPad, rightId);
		m_rightTouchId = rightId;
	}
	else
	{
		m_cameraTracker.Update(touchPad, rightId);
	}
}

ControlScheme::ControlScheme()
{
	m_leftTouchId = 0xFFFF;
	m_rightTouchId = 0xFFFF;
}

ControlSchemeList::~ControlSchemeList()
{
}

// every mapping of the three schemes without an input
ControlSchemeList::ControlSchemeList()
{
	for (int scheme = 0; scheme < 3; ++scheme)
	{
		for (int function = 0; function <ControlMappingTable::kFunctionCount; ++function)
		{
			m_schemes[scheme].m_mappings.m_entries[function] = ControlInputChannel(0);
			m_schemes[scheme].m_secondMappings.m_entries[function] = ControlInputChannel(0);
		}
	}
}

ControlSchemeList* ControlSchemeList::Get(unsigned int index)
{
	static ControlSchemeList s_lists[6];  // 0x00BE2828
	if (s_setUpLists[index] == 0)
	{
		ControlSchemeList* const list = &s_lists[index];
		const unsigned int advanced = index & 1;
		switch (index >> 1)
		{
		case UserControlOptions::kAltControl_Pad:
		default:
			list->Init_GamePad(advanced);
			s_setUpLists[index] = list;
			return list;
		case UserControlOptions::kAltControl_Tilt:
			list->SetAltControl1Mappings();
			s_setUpLists[index] = list;
			return list;
		case UserControlOptions::kAltControl_Touch:
			list->SetAltControl2Mappings();
			s_setUpLists[index] = list;
			return list;
		}
	}
	return s_setUpLists[index];
}

ControlSchemeList* ControlSchemeList::GetPadSchemeList(SlGamepad* pad, ::User* user)
{
	unsigned int scheme = pad->m_advancedControls;
	if (user != 0)
	{
		scheme += user->m_controlOptions.GetActiveAltControl() * 2;
	}
	return Get(scheme);
}
