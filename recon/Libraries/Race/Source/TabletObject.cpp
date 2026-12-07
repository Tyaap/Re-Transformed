// The tablet buttons have no matched symbols; the original file name is not known.
// The PC touch / tilt HUD buttons. Each one follows the tablet layout of the HUD setup (GameDatabase::m_HUDSetup): its
// position for the racer's control mode (the racer's user record: 0..2) and its scale, applied through the HUD object's
// override 2 and override 8. Pressing shows the pressed texture and a touch feedback animation in the TOUCH_FEEDBACK
// scene; releasing restores the button's own texture. The steering button also moves the map out of the way (HUD message
// HUD_MSG_MINIMAP_SET_MARKER_POSITION with the layout's map offset) and has a stick and a base that follow the touch point.
// All names in this file except the HUD and scene manager ones are descriptive; the g_HUDTablet* tables are per viewport
// scene object hashes.
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameDatabase.h"
#include "HUDSetup.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "User.h"
#include "World.h"
#include "HUDInstance.h"
#include "HUDManager.h"

#include "TabletObject.h"
#include "TabletSetup.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "SmoVector2.h"
#include "HUDObject_TabletPause.h"
#include "HUDObject_TabletWeaponBack.h"
#include "HUDObject_TabletWeaponForward.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"

namespace HUD
{
	namespace
	{
		const unsigned int kTexture_Pressed = 0x66699CC5;
	}

	void HUDObject::OffsetObjectPosition(float dx, float dy)
	{
		if (dx == 0.0f && dy == 0.0f)
		{
			return;
		}
		const unsigned int objectHash = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(objectHash);
		if (object != 0 && object->GetKeyFrameState() != 0)
		{
			CurrentKeyFrameState* const state = object->GetKeyFrameState();
			if (state != 0)
			{
				state->m_x = state->m_x + dx;
				state->m_y = state->m_y + dy;
			}
			object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() | OverrideType_Position));
		}
	}

// The tablet buttons' constructors: a TabletObject named after the button with its three HUD
// objects (area, button, frame; no extra object) and the usual show / hide animations.
	TabletObject::TabletObject(const char* name, unsigned int index, ObjectID object, int object2C, int button, int object30,
		GenHashTable_HUDHashes showA, GenHashTable_HUDHashes showB,
		GenHashTable_HUDHashes hideA, GenHashTable_HUDHashes hideB)
		: HUDObject(name, index, object, showA, showB, hideA, hideB)
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_scaleX = 1.0f;
		m_buttonObject = button;
		m_scaleY = 1.0f;
		m_object2C = object2C;
		m_object30 = object30;
		m_pressed = 0;
	}

	unsigned int TabletObject::GetTexture()
	{
		return 0xFF3631E9;
	}

	void TabletObject::Reset()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_scaleX = 1.0f;
		m_scaleY = 1.0f;
	}

	void TabletObject::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		float x = 0.0f;
		float y = 0.0f;
		Racer* const racer = RaceHandler::GetCarForViewport(m_viewColumn);
		if (racer != 0)
		{
			::User* const user = racer->m_pUser;
			if (user != 0 && GameDatabase::m_HUDSetup->m_tablet.GetPosition(m_eObjectID, user->m_controlOptions.m_buttonPosition, &x, &y) != 0 &&
				(x != m_x || y != m_y))
			{
				SetOverride2(x, y);
				m_x = x;
				m_y = y;
			}
		}
		x = 1.0f;
		y = 1.0f;
		if (GameDatabase::m_HUDSetup->m_tablet.GetScale(m_eObjectID, &x, &y) != 0 && (x != m_scaleX || y != m_scaleY))
		{
			SetOverride8(x, y);
			m_scaleX = x;
			m_scaleY = y;
		}
		if (m_eObjectID == HUD::HUD_OBJ_TABLET_STEERING)
		{
			x = 0.0f;
			y = 0.0f;
			const unsigned int mapHash = g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING].m_hashes[m_viewColumn];
			CObjectEntry* const map = ToolSceneManager()->GetSumoObject(mapHash);
			if (map != 0 && map->GetKeyFrameState() != 0)
			{
				if (GameDatabase::m_HUDSetup->m_tablet.GetMapOffset(map->GetKeyFrameState()->m_y, &x, &y) != 0)
				{
					const MsgParam offset[2] = { MsgParam(x), MsgParam(y) };
					RaceHandler::m_pWorld->m_pHUDManager->m_instances[m_viewColumn]->HandleMessage(HUD::HUD_MSG_MINIMAP_SET_MARKER_POSITION, offset, 2);
				}
			}
		}
	}

	// a touch ripple at the centre of an object row
	void TabletObject::ShowTouchFeedback(int row)
	{
		const unsigned int objectHash = g_HUDObjectNames[row].m_hashes[m_viewColumn];
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(objectHash);
		if (object == 0)
		{
			return;
		}
		SmoVector2 position;
		object->GetObjectPosition(position);
		position.x = object->GetObjectWidth() * 0.5f + position.x;
		position.y = object->GetObjectHeight() * 0.5f + position.y;
		if (!ToolSceneManager()->IsSceneCreated(Hash("TOUCH_FEEDBACK")))
		{
			ToolSceneManager()->CreateScene(Hash("TOUCH_FEEDBACK"), true, 0);
		}
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int end = Hash("TOUCH_FEEDBACK_ANIM_END");
		const unsigned int start = Hash("TOUCH_FEEDBACK_ANIM_START");
		scenes->PlayObjectAnimByHash(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"), start, end, PLAYBACK_LINEAR, true);
		CObjectEntry* const feedback = ToolSceneManager()->GetSumoObject(Hash("TOUCH_FEEDBACK\\TABLET_FEEDBACK"));
		if (feedback != 0)
		{
			feedback->SetOverrideType(static_cast<OverrideType>(feedback->GetOverrideType() | OverrideType_Position));
			CurrentKeyFrameState* const state = feedback->GetKeyFrameState();
			if (state != 0)
			{
				state->m_x = position.x;
				state->m_y = position.y;
			}
		}
	}

	void TabletObject::ApplyPosition()
	{
		const unsigned int objectHash = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(objectHash);
		if (object != 0 && object->GetKeyFrameState() != 0)
		{
			CurrentKeyFrameState* const state = object->GetKeyFrameState();
			if (state != 0)
			{
				state->m_x = m_x;
				state->m_y = m_y;
			}
			object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() | OverrideType_Position));
		}
	}

	void TabletObject::Press()
	{
		if (m_buttonObject != -1 && m_pressed == 0)
		{
			m_pressed = 1;
			const unsigned int button = g_HUDObjectNames[m_buttonObject].m_hashes[m_viewColumn];
			ToolSceneManager()->SetNewTexture(button, kTexture_Pressed);
			ShowTouchFeedback(m_buttonObject);
		}
	}

	void TabletObject::Release()
	{
		const int buttonObject = m_buttonObject;
		if (buttonObject != -1 && m_pressed == 1)
		{
			m_pressed = 0;
			const unsigned int texture = GetTexture();
			const unsigned int button = g_HUDObjectNames[buttonObject].m_hashes[m_viewColumn];
			ToolSceneManager()->SetNewTexture(button, texture);
			ShowTouchFeedback(m_buttonObject);
		}
	}

	void HUDObject_TabletSteering::Update(float deltaTime)
	{
		TabletObject::Update(deltaTime);
	}

	HUDObject_TabletSteering::HUDObject_TabletSteering(unsigned int index)
		: TabletObject("TabletSteering", index, HUD::HUD_OBJ_TABLET_STEERING, HUD::HUD_OBJ_STEERING_POINTER,
			HUD::HUD_OBJ_TABLET_STEERING_ICON_DOME, HUD::HUD_OBJ_STEERING_EXTENT_POINTER,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		m_stickX = 0.0f;
		m_stickY = 0.0f;
		m_areaObject = HUD::HUD_OBJ_STEERING_MOVE_AREA_POINTER;
		m_baseX = 0.0f;
		m_baseY = 0.0f;
	}

	unsigned int HUDObject_TabletSteering::GetTexture()
	{
		return 0xBDDFB5B4;
	}

	void HUDObject_TabletSteering::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);
		const unsigned int areaHash = g_HUDObjectNames[m_areaObject].m_hashes[m_viewColumn];
		CObjectEntry* const area = ToolSceneManager()->GetSumoObject(areaHash);
		if (area != 0)
		{
			area->ShowObject();
		}
	}

	void HUDObject_TabletSteering::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		const unsigned int areaHash = g_HUDObjectNames[m_areaObject].m_hashes[m_viewColumn];
		CObjectEntry* const area = ToolSceneManager()->GetSumoObject(areaHash);
		if (area != 0)
		{
			area->HideObject();
		}
	}

	bool HUDObject_TabletSteering::IsPointInside(float x, float y)
	{
		const unsigned int areaHash = g_HUDObjectNames[m_areaObject].m_hashes[m_viewColumn];
		CObjectEntry* const area = ToolSceneManager()->GetSumoObject(areaHash);
		if (area == 0)
		{
			return false;
		}
		float corners[8];
		area->GetCornerVerts(corners);
		return x >= corners[0] && x <= corners[2] && corners[1] <= y && y <= corners[5];
	}

	// the first enable remembers where the stick and its base start; later ones put them back
	void HUDObject_TabletSteering::Enable()
	{
		m_on = 1;
		const unsigned int stickHash = g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING_ICON_DOME].m_hashes[m_viewColumn];
		CObjectEntry* const stick = ToolSceneManager()->GetSumoObject(stickHash);
		if (stick != 0)
		{
			CurrentKeyFrameState* const state = stick->GetKeyFrameState();
			if (state != 0)
			{
				if (m_stickX == 0.0f && m_stickY == 0.0f)
				{
					m_stickX = state->m_x;
					m_stickY = state->m_y;
				}
				else
				{
					state->m_x = m_stickX;
					state->m_y = m_stickY;
				}
			}
		}
		const unsigned int baseHash = g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING_ICON].m_hashes[m_viewColumn];
		CObjectEntry* const base = ToolSceneManager()->GetSumoObject(baseHash);
		if (base != 0)
		{
			CurrentKeyFrameState* const state = base->GetKeyFrameState();
			if (state != 0)
			{
				if (m_baseX == 0.0f && m_baseY == 0.0f)
				{
					m_baseX = state->m_x;
					m_baseY = state->m_y;
					return;
				}
				state->m_x = m_baseX;
				state->m_y = m_baseY;
			}
		}
	}

	// moves the stick and its base by the touch point's offset from the steering area's centre
	void HUDObject_TabletSteering::SetStickPosition(float x, float y)
	{
		float dy = 0.0f;
		float dx = 0.0f;
		const unsigned int areaHash = g_HUDObjectNames[m_object2C].m_hashes[m_viewColumn];
		CObjectEntry* const area = ToolSceneManager()->GetSumoObject(areaHash);
		if (area != 0)
		{
			float corners[8];
			area->GetCornerVerts(corners);
			dx = x - (corners[2] + corners[0]) * 0.5f;
			dy = y - (corners[5] + corners[1]) * 0.5f;
		}
		const unsigned int stickHash = g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING_ICON_DOME].m_hashes[m_viewColumn];
		CObjectEntry* const stick = ToolSceneManager()->GetSumoObject(stickHash);
		if (stick != 0)
		{
			CurrentKeyFrameState* const state = stick->GetKeyFrameState();
			if (state != 0)
			{
				state->m_x = m_stickX + dx;
				state->m_y = m_stickY + dy;
			}
			stick->SetOverrideType(static_cast<OverrideType>(stick->GetOverrideType() | OverrideType_Position));
		}
		const unsigned int baseHash = g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING_ICON].m_hashes[m_viewColumn];
		CObjectEntry* const base = ToolSceneManager()->GetSumoObject(baseHash);
		if (base != 0)
		{
			CurrentKeyFrameState* const state = base->GetKeyFrameState();
			if (state != 0)
			{
				state->m_x = m_baseX + dx;
				state->m_y = m_baseY + dy;
			}
			base->SetOverrideType(static_cast<OverrideType>(base->GetOverrideType() | OverrideType_Position));
		}
	}

	unsigned int HUDObject_TabletWeapon::GetTexture()
	{
		return 0x467EFED5;
	}

	unsigned int HUDObject_TabletStunt::GetTexture()
	{
		return 0xDE6B05CB;
	}

	unsigned int HUDObject_TabletRearView::GetTexture()
	{
		return 0x642A1336;
	}

	unsigned int HUDObject_TabletAcceleration::GetTexture()
	{
		return 0xE29E45F5;
	}

	HUDObject_TabletAcceleration::HUDObject_TabletAcceleration(unsigned int index)
		: TabletObject("TabletAcceleration", index, HUD::HUD_OBJ_TABLET_ACCELERATION, 0x20F, 0x210, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletPause::HUDObject_TabletPause(unsigned int index)
		: TabletObject("TabletPause", index, HUD::HUD_OBJ_TABLET_PAUSE, 0x212, 0x213, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletRearView::HUDObject_TabletRearView(unsigned int index)
		: TabletObject("TabletRearView", index, HUD::HUD_OBJ_TABLET_REAR_VIEW, 0x215, 0x216, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletStunt::HUDObject_TabletStunt(unsigned int index)
		: TabletObject("TabletStunt", index, HUD::HUD_OBJ_TABLET_STUNT, 0x21E, 0x21F, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletWeapon::HUDObject_TabletWeapon(unsigned int index)
		: TabletObject("TabletWeapon", index, HUD::HUD_OBJ_TABLET_WEAPON, 0x221, 0x222, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletWeaponBack::HUDObject_TabletWeaponBack(unsigned int index)
		: TabletObject("TabletWeaponBack", index, HUD::HUD_OBJ_TABLET_WEAPON_BACKWARD, 0x224, 0x225, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	HUDObject_TabletWeaponForward::HUDObject_TabletWeaponForward(unsigned int index)
		: TabletObject("TabletWeaponForward", index, HUD::HUD_OBJ_TABLET_WEAPON_FORWARD, 0x227, 0x228, -1,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}
}
