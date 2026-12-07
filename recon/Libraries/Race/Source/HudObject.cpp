// ~HUDObject() is defined in HUDObject_GMCentralTextString.cpp. Functions that are not part of this decomp file are
// written here.
// Identifiers that are not from the matched symbols are descriptive guesses: the g_* globals, the k* constants, the helper
// functions, the parameter and local names, m_pName, m_eObjectID, m_show/m_hideAnimHashA/B, SetObjectOverride2/8 and
// SceneManager::GetOverrideType. Fields that other reconstructed files already use keep their offset names; what this
// file shows about them:
// m_showPending   set elsewhere; when non-zero Update shows the object (only in race situation 4) and clears it
// m_viewColumn   second constructor argument; column of the scene object hash table and index of the viewport colour (0..4)
// m_transition  transition state, see HUDObjectTransition
// m_on  enabled flag: cleared by Disable, gates Show / IsActive / StartTransition
#include "CurrentKeyFrameState.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	int HUDObject::IsTransitionActive() const
	{
		return m_transition != HUDObjectTransition_Shown && m_transition != HUDObjectTransition_Hidden;
	}

	HUDObject::HUDObject(const char* name, unsigned int index, ObjectID objectID,
		GenHashTable_HUDHashes showAnimHashA, GenHashTable_HUDHashes showAnimHashB,
		GenHashTable_HUDHashes hideAnimHashA, GenHashTable_HUDHashes hideAnimHashB)
	{
		m_pName = name;
		m_viewColumn = index;
		m_eObjectID = objectID;
		m_showAnimHashA = showAnimHashA;
		m_showAnimHashB = showAnimHashB;
		m_hideAnimHashA = hideAnimHashA;
		m_hideAnimHashB = hideAnimHashB;
		m_on = 0;
		m_transition = HUDObjectTransition_Hidden;
		m_showPending = 0;
	}

	void HUDObject::Enable()
	{
		m_on = 1;
	}

	void HUDObject::SetOverride2(float a, float b)
	{
		if (m_on != 0)
		{
			SetObjectOverride2(m_eObjectID, a, b);
		}
	}

	void HUDObject::SetOverride8(float a, float b)
	{
		if (m_on != 0)
		{
			SetObjectOverride8(m_eObjectID, a, b);
		}
	}

	// the viewport's colour: every viewport has the same yellow
	SlColour<0, 1, 2, 3> HUDObject::GetViewportColour()
	{
		unsigned int colours[5];
		colours[0] = 0xFFFFE300;
		colours[1] = 0xFFFFE300;
		colours[2] = 0xFFFFE300;
		colours[3] = 0xFFFFE300;
		colours[4] = 0xFFFFE300;
		SlColour<0, 1, 2, 3> colour;
		colour.m_packed = colours[m_viewColumn];
		return colour;
	}

	void HUDObject::Disable()
	{
		m_on = 0;
		Hide(1);
	}

	void HUDObject::Reset()
	{
		m_transition = HUDObjectTransition_Hidden;
		m_showPending = 0;

		// the hash is read again for each call, and before the scene manager is fetched
		unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetToKeyframe(object, HUDHash_KEYFRAME_0, true);

		object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetOverrideType(object, OverrideType_None);
		Hide(1);
	}

	// non-zero: play the show animation; zero: play the hide animation
	void HUDObject::StartTransition(unsigned int show)
	{
		if (m_on == 0)
		{
			return;
		}

		if (show != 0)
		{
			if (m_showAnimHashA != HUDHash_None && m_showAnimHashB != HUDHash_None)
			{
				const GenHashTable_HUDHashes animA = m_showAnimHashA;
				const GenHashTable_HUDHashes animB = m_showAnimHashB;
				const unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, animA, animB, PLAYBACK_LINEAR, true);
			}
			m_transition = HUDObjectTransition_Showing;
			OnTransitionOnStart();
		}
		else
		{
			// the show hashes are tested here as well, then the hide pair is played.
			if (m_showAnimHashA != HUDHash_None && m_showAnimHashB != HUDHash_None)
			{
				const GenHashTable_HUDHashes animB = m_hideAnimHashB;
				const GenHashTable_HUDHashes animA = m_hideAnimHashA;
				const unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, animA, animB, PLAYBACK_LINEAR, true);
			}
			m_transition = HUDObjectTransition_Hiding;
			OnTransitionOffStart();
		}
	}

	int HUDObject::IsActive() const
	{
		if (m_on != 0)
		{
			const unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
			if (ToolSceneManager()->IsObjectActive(object))
			{
				return 1;
			}
		}
		return 0;
	}

	void HUDObject::Hide(unsigned int flag)
	{
		const unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, flag != 0);
	}

	void HUDObject::Show(unsigned int flag)
	{
		if (m_on != 0)
		{
			const unsigned int object = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, flag != 0);
		}
	}

	// Writes two floats into the state of one of this viewport's scene objects (any HUD object,
	// not only this one) and switches on its OverrideType_Position for it.
	void HUDObject::SetObjectOverride2(ObjectID objectID, float x, float y)
	{
		unsigned int object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
		if (state != 0)
		{
			state->m_x = x;
			state->m_y = y;
		}

		object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		const unsigned int overrideType = ToolSceneManager()->GetOverrideType(object);

		object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetOverrideType(object,
			static_cast<OverrideType>(overrideType | OverrideType_Position));
	}

	// Same as SetObjectOverride2 for the next pair of floats and OverrideType_Scale.
	void HUDObject::SetObjectOverride8(ObjectID objectID, float scaleX, float scaleY)
	{
		unsigned int object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
		if (state != 0)
		{
			state->m_scaleX = scaleX;
			state->m_scaleY = scaleY;
		}

		object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		const unsigned int overrideType = ToolSceneManager()->GetOverrideType(object);

		object = g_HUDObjectNames[objectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetOverrideType(object,
			static_cast<OverrideType>(overrideType | OverrideType_Scale));
	}

	void HUDObject::Update(float /*deltaTime*/)
	{
		if (m_on != 0)
		{
			switch (m_transition)
			{
			case HUDObjectTransition_Showing:
				if (!IsActive())
				{
					OnTransitionOnEnd();
					m_transition = HUDObjectTransition_Shown;
				}
				break;

			case HUDObjectTransition_Hiding:
				if (!IsActive())
				{
					OnTransitionOffEnd();
					m_transition = HUDObjectTransition_Hidden;
				}
				break;
			}
		}

		if (m_showPending != 0)
		{
			if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
			{
				Show(1);
			}
			m_showPending = 0;
		}
	}
}
