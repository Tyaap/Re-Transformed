// The remote controlled weapon game mode's reticule (object row 0x13). ShowReticule shows its five scene pieces (per view:
// five tables) and plays the overheat piece's animation (key frame HASH_OVERHEAT_START to itself).
// The five tables and the key frame hash are descriptive (the names are not known).
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_GMDRCReticule.h"
#include "HUDObjectNames.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/Race/Source/TextHashes.h"

namespace HUD
{
	HUDObject_GMDRCReticule::HUDObject_GMDRCReticule(unsigned int index)
		: HUDObject("GMDRCReticule", index, HUD::HUD_OBJ_RETICULE_GROUP,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
	}

	void HUDObject_GMDRCReticule::ShowReticule()
	{
		if (m_on == 0)
		{
			return;
		}

		const unsigned int reticuleGroup = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(reticuleGroup, true);
		const unsigned int reticuleMain = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_MAIN].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(reticuleMain, true);
		const unsigned int reticuleOverheat = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_OVERHEAT].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(reticuleOverheat, true);
		const unsigned int reticuleRed = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_RED].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(reticuleRed, true);
		const unsigned int reticuleYellow = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_YELLOW].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(reticuleYellow, true);
		const unsigned int reticuleOverheat2 = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_OVERHEAT].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(reticuleOverheat2, HASH_OVERHEAT_START, HASH_OVERHEAT_START, PLAYBACK_LINEAR, true);
	}

// HideReticule hides the reticule object (HUD object row 0x13); SetPosition stores the position
// and writes it into the state of the reticule's object with
// override type 2.
	void HUDObject_GMDRCReticule::HideReticule()
	{
		if (m_on != 0)
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_GROUP].m_hashes[static_cast<unsigned int>(m_viewColumn)];
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(object, true);
		}
	}

	void HUDObject_GMDRCReticule::SetPosition(float x, float y)
	{
		if (m_on == 0)
		{
			return;
		}
		m_x = x;
		m_y = y;
		CurrentKeyFrameState* const state = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
			->GetObjectState(g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn]);
		if (state != 0)
		{
			state->m_x = m_x;
			state->m_y = m_y;
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
			->SetOverrideType(g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn], OverrideType_Position);
	}

// Reset: the HUD object resets and the reticule's state clears.
	void HUDObject_GMDRCReticule::Reset()
	{
		HUD::HUDObject::Reset();
		m_x = 0.0f;
		m_y = 0.0f;
	}
}
