// The reticule is a scene object that follows a rectangle (m_position: the on-screen box of the
// target) and shrinks with its range: ApplyScaling picks a keyframe by where the range lies between two limits in the HUD setup record and places the object at the middle
// of the rectangle. Update hides it again while no target is locked (m_lockState 0).
//
// Identifiers that are not from the matched symbols are
// descriptive guesses: every member named in w31.overrides.csv (m_reticuleObjectID, m_lockState,
// m_fPivotX, m_unused38, m_fPivotY), the g_* globals (g_HUDScreenOffsetX/Y, the two floats the position gets added to), GetSceneManager, kObjectID_*
// and kHash_*; the hashes are name hashes whose strings are not known.
#include "CurrentKeyFrameState.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameDatabase.h"
#include "HUDSetup.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_HomingReticule.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/HUDObject.h"
#include "Libraries/Race/Source/WeaponFx.h"

float g_HUDScreenOffsetX;                                         // 0x00BD4FB0
float g_HUDScreenOffsetY;                                                    // 0x00BD4FAC

namespace HUD
{
	namespace
	{
		const unsigned int kHash_RangeKeyframeFrom = 0xD1B772B9;
		const unsigned int kHash_RangeKeyframeTo = 0xF0B36A04;

		const int kReticuleObjectID = 0x10B;        // scene object row used by ApplyScaling
	}

	HUDObject_HomingReticule::HUDObject_HomingReticule(unsigned int index)
		: HUDObject("HomingReticule", index, HUD::HUD_OBJ_RETICULE_LAND_GROUP,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
		m_reticuleObjectID = kReticuleObjectID;
		m_fPivotX = 0.5f;
		m_unused38 = 0;
		m_fPivotY = 0.5f;
		m_lockState = 0;
		m_unused38 = 0;
		m_position.m_left = 0.0f;
		m_position.m_top = 0.0f;
		m_position.m_right = 0.0f;
		m_position.m_bottom = 0.0f;
		m_position.m_range = 0.0f;
	}

	void HUDObject_HomingReticule::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}

		HUDObject::Update(deltaTime);

		if (IsTransitionActive() == 0 && m_lockState == 0)
		{
			unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
			if (ToolSceneManager()->IsObjectVisible(object) != 0)
			{
				object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(object, true);
			}
			object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
			ToolSceneManager()->SetOverrideType(object, OverrideType_None);
		}
	}
	void HUDObject_HomingReticule::ApplyScaling() const
	{
		const float width = m_position.m_right - m_position.m_left;
		const float centreX = width * 0.5f + m_position.m_left;
		const float height = m_position.m_top - m_position.m_bottom;
		const float centreY = height * 0.5f + m_position.m_bottom;

		const float rangeMin = GameDatabase::m_HUDSetup->m_rangeMin;
		const float rangeMax = GameDatabase::m_HUDSetup->m_rangeMax;

		float range = rangeMin;
		if (!(rangeMin > m_position.m_range))
		{
			range = rangeMax;
			if (!(m_position.m_range > rangeMax))
			{
				range = m_position.m_range;
			}
		}

		unsigned int object = g_HUDObjectNames[m_reticuleObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectKeyframeByHash(object, kHash_RangeKeyframeFrom, kHash_RangeKeyframeTo,
			1.0f - (range - rangeMin) / (rangeMax - rangeMin), true);

		object = g_HUDObjectNames[m_reticuleObjectID].m_hashes[m_viewColumn];
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
		if (state != 0)
		{
			state->m_x = (g_HUDScreenOffsetX + centreX) * kUnitsToScene;
			state->m_y = (g_HUDScreenOffsetY + centreY) * kUnitsToScene;
		}

		object = g_HUDObjectNames[m_reticuleObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetOverrideType(object, OverrideType_Position);
	}

// SetPosition: the position (box and range) is taken, the target locked, the reticule scaled to it
// and shown.
	void HUDObject_HomingReticule::SetPosition(const HUD::HomingReticulePosition& position)
	{
		if (m_on == 0)
		{
			return;
		}
		m_position = position;
		m_lockState = 1;
		ApplyScaling();
		Show(1);
	}

// Reset clears the target and the position; OnTransitionOffEnd drops the target only.
	void HUDObject_HomingReticule::Reset()
	{
		HUD::HUDObject::Reset();
		m_unused38 = 0;
		m_lockState = 0;
		m_position.m_left = 0.0f;
		m_position.m_top = 0.0f;
		m_position.m_right = 0.0f;
		m_position.m_bottom = 0.0f;
		m_position.m_range = 0.0f;
	}

	void HUDObject_HomingReticule::OnTransitionOffEnd()
	{
		m_lockState = 0;
	}
}
