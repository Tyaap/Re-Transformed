#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "HUDManager.h"
#include "HUDObject_HomingBoltReticule.h"
#include "HUDObject_LockOnReticule.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/HUDObject.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kMaxLocks = 5;
	}

	void HUDObject_HomingBoltReticule::SetHasTarget(unsigned int hasTarget)
	{
		if (m_on == 0)
		{
			return;
		}

		const HUD::HomingBoltReticuleState state = m_state;
		if (hasTarget != 0)
		{
			if (state == HomingBoltReticuleState_Idle || state == HomingBoltReticuleState_Cooling)
			{
				m_state = HomingBoltReticuleState_Acquiring;
				const unsigned int object = g_HUDObjectNames[m_objectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HASH_TARGET_START, kLockTo, PLAYBACK_LINEAR, true);

				HUD::HUDManager* const manager = RaceHandler::m_pWorld->m_pHUDManager;
				manager->HandleMessage(HUD::HUD_MSG_SOUND_AIR_LOCK_HIGHLIGHT, m_viewColumn, 0, 0);
				return;
			}
			if (state == HomingBoltReticuleState_Losing)
			{
				m_state = HomingBoltReticuleState_Locked;
				m_lostTimer = 0.0f;
			}
		}
		else
		{
			if (state == HomingBoltReticuleState_Acquiring || state == HomingBoltReticuleState_Locked)
			{
				m_state = HomingBoltReticuleState_Losing;
			}
		}
	}

	void HUDObject_HomingBoltReticule::SetParams(const HUD::HomingBoltReticuleParams& params)
	{
		if (m_on == 0)
		{
			return;
		}

		m_params = params;

		for (unsigned int i = 0; i < kMaxLocks; ++i)
		{
			if (i < m_params.m_numLocks)
			{
				m_locks[i]->Show(1);
				m_locks[i]->SetPosition(m_params.m_points[i]);
				m_locks[i]->SetNumLockons(m_params.m_lockCounts[i]);
			}
			else
			{
				m_locks[i]->Hide(1);
				m_locks[i]->Reset();
			}
		}

		SetHasTarget(m_params.m_hasTarget);
	}
}
