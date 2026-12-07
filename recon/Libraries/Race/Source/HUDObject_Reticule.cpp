#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_Reticule.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/HUDObject.h"
#include "Libraries/Race/Source/WeaponFx.h"

namespace HUD
{
	void HUDObject_Reticule::SetHasTarget(unsigned int hasTarget)
	{
		if (m_on == 0 || m_state == ReticuleState_Overheated)
		{
			return;
		}

		if (hasTarget != 0)
		{
			if (m_state == ReticuleState_Idle || m_state == ReticuleState_Cooling)
			{
				m_state = ReticuleState_Acquiring;
				const unsigned int reticuleMain = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_MAIN].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(reticuleMain, HASH_TARGET_START, kLockTo, PLAYBACK_LINEAR, true);
				return;
			}
			if (m_state == ReticuleState_Losing)
			{
				m_state = ReticuleState_Locked;
				m_lostTimer = 0.0f;
			}
		}
		else
		{
			if (m_state == ReticuleState_Acquiring || m_state == ReticuleState_Locked)
			{
				m_state = ReticuleState_Losing;
			}
		}
	}

	void HUDObject_Reticule::SetOverheating(unsigned int overheating)
	{
		if (m_on == 0)
		{
			return;
		}

		if (overheating == 0)
		{
			if (m_state == ReticuleState_Overheated)
			{
				const unsigned int reticuleOverheat = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_OVERHEAT].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(reticuleOverheat, HASH_OVERHEAT_END, HASH_OVERHEAT_START, PLAYBACK_LINEAR, true);
				m_state = ReticuleState_Cooling;
			}
		}
		else if (m_state != ReticuleState_Overheated)
		{
			const unsigned int reticuleOverheat = g_HUDObjectNames[HUD::HUD_OBJ_RETICULE_OVERHEAT].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(reticuleOverheat, HASH_OVERHEAT_START, HASH_OVERHEAT_END, PLAYBACK_LINEAR, true);
			m_state = ReticuleState_Overheated;
		}
	}
// SetTargetPosition: the target's screen position, given in thousandths.
	void HUDObject_Reticule::SetTargetPosition(float x, float y)
	{
		if (m_on != 0)
		{
			m_targetX = x * 0.001f;
			m_targetY = y * 0.001f;
		}
	}
}
