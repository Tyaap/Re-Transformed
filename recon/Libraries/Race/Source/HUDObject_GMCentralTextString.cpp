// Reset(), Update(float) and StartTransition(unsigned int) are not part of this decomp file.
// Identifiers that are not from the matched symbols (the g_* globals, the k* constants, m_eState, m_fDisplayTime, the
// parameter and local names) are descriptive guesses. The hashes are name hashes whose strings are not known.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMCentralTextString.h"
#include "HUDObjectNames.h"

namespace HUD
{
	namespace
	{
		const ObjectID kObjectID_GMCentralTextString = HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP;
	}

	// ~HUDObject is the empty header inline (inlinedtor; 0x007182D0 is the scalar deleting destructor)

	HUDObject_GMCentralTextString::HUDObject_GMCentralTextString(unsigned int index)
		: HUDObject("GMCentralTextString", index, kObjectID_GMCentralTextString,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_END))
	{
	}

	void HUDObject_GMCentralTextString::ShowString()
	{
		if (m_on != 0)
		{
			// the SceneManager functions do not use the scene manager object, but it is still fetched before each call
			// (after the object's hash)
			const unsigned int group = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(group, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			const unsigned int shown = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(shown, true);
			m_eState = CentralTextState_Showing;
		}
	}

	void HUDObject_GMCentralTextString::HideString()
	{
		if (m_on != 0)
		{
			m_eState = CentralTextState_Hiding;
			const unsigned int group = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(group,
				HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
		}
	}

	// a text id of 0 hides the element
	void HUDObject_GMCentralTextString::SetText(unsigned int textId, float displayTime)
	{
		if (textId == 0)
		{
			Hide(1);
			return;
		}

		m_fDisplayTime = displayTime;
		Show(1);
		const unsigned int text = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(text, textId);
	}

	int HUDObject_GMCentralTextString::IsFinished()
	{
		const unsigned int group = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP].m_hashes[m_viewColumn];
		return !ToolSceneManager()->IsObjectActive(group);
	}

// Update: an active string updates as a HUD object and steps its state: 2 waits for the show to finish (then 3),
// 3 holds for its time (then 5), 4 waits for the hide to finish (then 5), and 5 hides it (the hide call with 1) with its element.
	void HUDObject_GMCentralTextString::Update(float dt)
	{
		if (m_on == 0)
		{
			return;
		}
		HUD::HUDObject::Update(dt);
		HUD::CentralTextState& state = m_eState;
		switch (state)
		{
		case CentralTextState_Showing:
			if (IsFinished() != 0)
			{
				state = CentralTextState_Shown;
				return;
			}
			break;
		case CentralTextState_Shown:
		{
			if (m_fDisplayTime > 0.0f)
			{
				const float left = m_fDisplayTime - dt;
				m_fDisplayTime = left;
				if (left <= 0.0f)
				{
					state = CentralTextState_Hide;
					return;
				}
			}
			break;
		}
		case CentralTextState_Hiding:
			if (IsFinished() != 0)
			{
				state = CentralTextState_Hide;
				return;
			}
			break;
		case CentralTextState_Hide:
		{
			Hide(1);
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TEXT_STRING_GROUP].m_hashes[static_cast<unsigned int>(m_viewColumn)];
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(object, true);
			return;
		}
		}
	}

// 0x00714540: forwards to HUD::HUDObject::Reset (0x00711A30)
	void HUDObject_GMCentralTextString::Reset()
	{
		this->::HUD::HUDObject::Reset();
	}
}
