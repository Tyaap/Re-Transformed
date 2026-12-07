// Reset and Show(unsigned int) of both classes are not part of this decomp file.
// Identifiers that are not from the matched symbols are descriptive guesses: the g_* globals, the k* constants (the ObjectID
// values are the table rows the code reads; what each scene object shows is not known, so most are named by number),
// GetSceneManager, m_fStarPowerTimeLeft, m_fStarPowerDuration, m_bHidePartsPending, SceneManager::StopObjectAnim (named by the
// request of this file) and the parameter names. The hashes are name hashes whose strings are not known.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"

#include "HUDObject_StarBar.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		// the four hashes handed to the HUDObject constructor (show pair, hide pair)

		const unsigned int kHash_EnableFrom = 0xFC6DB270;       // StarBar, EnableStarPower
		const unsigned int kHash_EnableTo = 0x6BE98721;
		const unsigned int kHash_ECFrom = 0x4DA344FA;           // object EC, Activate / Reload
		const unsigned int kHash_ECTo = 0x5F06C5E9;
		const unsigned int kAnim_KEYFRAME_2 = HUDHash_KEYFRAME_2;   // object ED, Enable / Reload
		const unsigned int kHash_KeyframeFired = 0xB842F4B7;    // object ED, FireAllStar

		const int kPlayCount_Minus1 = -1;   // sixth argument of the 7-argument PlayObjectAnimByHash
	}

	HUDObject_StarBar::HUDObject_StarBar(unsigned int index)
		: HUDObject("StarBar", index, HUD::HUD_OBJ_STARBAR_V2,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
		m_fStarPowerTimeLeft = 0.0f;
		m_fStarPowerDuration = 0.0f;
		m_bHidePartsPending = 1;
		m_shownStars = 0;
		m_lastValue = -1.0f;
	}

	void HUDObject_StarBar::EnableStarPower()
	{
		if (m_on != 0)
		{
			unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_V2].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, kHash_EnableFrom, kHash_EnableFrom, kHash_EnableTo,
				PLAYBACK_LINEAR, kPlayCount_Minus1, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_RING_LARGE_V2].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(object, kAnim_KEYFRAME_2, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_ANIM_START, HUDHash_ANIM_START, HUDHash_ANIM_END,
				PLAYBACK_LINEAR, kPlayCount_Minus1, true);
		}
	}

	void HUDObject_StarBar::ActivateStarPower(float duration)
	{
		if (m_on != 0)
		{
			m_fStarPowerDuration = duration;
			m_fStarPowerTimeLeft = duration;

			unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_RING_LARGE_V2].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_V2].m_hashes[m_viewColumn];
			ToolSceneManager()->StopObjectAnim(object);
			object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, kHash_ECFrom, kHash_ECFrom, kHash_ECTo,
				PLAYBACK_LINEAR, kPlayCount_Minus1, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->StopObjectAnim(object);
		}
	}

	void HUDObject_StarBar::DeactivateStarPower()
	{
		m_starPowerActive = 0;

		unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_V2].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(object, true);
		object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_V2].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, true);
		object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->StopObjectAnim(object);

		m_bHidePartsPending = 1;
	}

	void HUDObject_StarBar::FireAllStar()
	{
		unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->SetToKeyframe(object, kHash_KeyframeFired, true);
		object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON].m_hashes[m_viewColumn];
		ToolSceneManager()->StopObjectAnim(object);
	}

	void HUDObject_StarBar::ReloadAllStar()
	{
		unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->SetToKeyframe(object, kAnim_KEYFRAME_2, true);
		object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(object, kHash_ECFrom, kHash_ECFrom, kHash_ECTo,
			PLAYBACK_LINEAR, kPlayCount_Minus1, true);
	}

	HUDObject_ModThing::HUDObject_ModThing(unsigned int index)
		: HUDObject("ModThing", index, HUD::HUD_OBJ_MOD_GROUP,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
		m_modGroupEnabled = 0;
	}

	// m_modGroupEnabled records whether the group is enabled
	void HUDObject_ModThing::EnableModGroup(unsigned int enable)
	{
		if (enable != 0)
		{
			Enable();
			m_modGroupEnabled = 1;
			return;
		}

		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, true);
		Disable();
		m_modGroupEnabled = 0;
	}

	void HUDObject_ModThing::WakeModGroup(unsigned int wake)
	{
		if (wake != 0)
		{
			if (m_modGroupEnabled == 0)
			{
				EnableModGroup(wake);
			}
			unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			return;
		}

		// the show animation with its two hashes swapped
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(object, HUDHash_ANIM_ON_END, HUDHash_ANIM_ON_START, PLAYBACK_LINEAR, true);
	}

	void HUDObject_ModThing::SetModGroupTexture(unsigned int texture)
	{
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_ICON].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(object, texture);
	}

	// does nothing while the object of the element is active
	void HUDObject_ModThing::SetModIconVisible(unsigned int visible)
	{
		unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
		if (!ToolSceneManager()->IsObjectActive(object))
		{
			object = g_HUDObjectNames[HUD::HUD_OBJ_MOD_GROUP].m_hashes[m_viewColumn];
			SceneManager* const sceneManager = ToolSceneManager();
			if (visible != 0)
			{
				sceneManager->ShowObject(object, true);
			}
			else
			{
				sceneManager->HideObject(object, true);
			}
		}
	}

	void HUDObject_StarBar::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);

			if (m_bHidePartsPending != 0)
			{
				unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_WEAPON_ALLSTAR_ICON_GROUP].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(object, true);
				object = g_HUDObjectNames[HUD::HUD_OBJ_STARBAR_RING_LARGE_V2].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(object, true);
				object = g_HUDObjectNames[HUD::HUD_OBJ_SPINNING_STARS_GROUP].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(object, true);
				object = g_HUDObjectNames[HUD::HUD_OBJ_RING_TIMER].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(object, true);
				m_bHidePartsPending = 0;
			}

			if (m_fStarPowerTimeLeft > 0.0f)
			{
				m_fStarPowerTimeLeft -= deltaTime;
				if (m_fStarPowerTimeLeft <= 0.0f)
				{
					DeactivateStarPower();
				}
			}
		}
	}

	void HUDObject_StarBar::Reset()
	{
		HUD::HUDObject::Reset();
		m_fStarPowerTimeLeft = 0.0f;
		m_bHidePartsPending = 1;
		m_fStarPowerDuration = 0.0f;
		m_shownStars = 0;
		m_lastValue = -1.0f;
	}

// Show: before the race proper (situation 4) the bar only remembers that it is wanted.
	void HUDObject_StarBar::Show(unsigned int how)
	{
		if (RaceHandler::m_eRaceSituation != ::eRaceSituation_Racing)
		{
			m_showPending = 1;
			return;
		}
		HUD::HUDObject::Show(how);
	}

// HUDObject_ModThing::Reset: the HUD object resets and its state clears.
	void HUDObject_ModThing::Reset()
	{
		HUD::HUDObject::Reset();
		m_modGroupEnabled = 0;
	}

// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
	void HUDObject_ModThing::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}
}
