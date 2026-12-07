// The reticule that shows how many targets a weapon has locked on (0..5 pips). SetPosition keeps the on-screen position
// (in thousandths); SetNumLockons plays the pip animation for the new count when it grew (and the "new lock" flash), and on
// a drop to 0 calls the object's Reset.
// Assumed: the member names m_pipObjectRow, m_flashing, m_x/m_y and m_numLockons are descriptive; the flash plays on the
// base's object row. The pip key frame hashes (SetNumLockons) are name hashes whose strings are not known.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_LockOnReticule.h"
#include "Point.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/HUDObject.h"

namespace HUD
{
	namespace
	{
		const unsigned int kFlashFrom = 0x2225D67A;
		const unsigned int kFlashTo = 0xA692600C;
	}

	void HUDObject_LockOnReticule::SetPosition(const HUD::Point& position)
	{
		if (m_on != 0)
		{
			m_x = static_cast<float>(position.m_x * kUnitsToScene);
			m_y = static_cast<float>(position.m_y * kUnitsToScene);
		}
	}

	void HUDObject_LockOnReticule::SetNumLockons(unsigned int count)
	{
		if (m_on == 0)
		{
			return;
		}

		if (m_numLockons < count)
		{
			m_flashing = 1;
			unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, kFlashFrom, kFlashTo, PLAYBACK_LINEAR, true);

			// the pip animation: pip N plays key frame N-1 -> N
			switch (count)
			{
			case 1:
				object = g_HUDObjectNames[m_pipObjectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_POS_0, HUDHash_POS_1, PLAYBACK_LINEAR, true);
				break;
			case 2:
				object = g_HUDObjectNames[m_pipObjectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_POS_1, HUDHash_POS_2, PLAYBACK_LINEAR, true);
				break;
			case 3:
				object = g_HUDObjectNames[m_pipObjectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_POS_2, HUDHash_POS_3, PLAYBACK_LINEAR, true);
				break;
			case 4:
				object = g_HUDObjectNames[m_pipObjectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_POS_3, HUDHash_POS_4, PLAYBACK_LINEAR, true);
				break;
			case 5:
				object = g_HUDObjectNames[m_pipObjectRow].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_POS_4, HUDHash_POS_5, PLAYBACK_LINEAR, true);
				break;
			}
		}
		else if (count == 0)
		{
			Reset();
		}
		m_numLockons = count;
	}
}
