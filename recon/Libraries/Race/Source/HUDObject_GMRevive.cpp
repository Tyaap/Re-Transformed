// Reset() and Update(float) are not part of this decomp file.
// Identifiers that are not from the matched symbols (the g_* globals, the k* constants, the parameter and local names) are
// descriptive guesses. The hashes are name hashes whose strings are not known.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeConga.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMRevive.h"
#include "HUDObject_GMShinobi.h"
#include "HUDTextObject.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const ObjectID kObjectID_GMRevive = HUD::HUD_OBJ_MONKEYBALL_REVIVE;

		const unsigned int kHash_ShowAnimA = 0xA90D9329;    // also the third argument when hiding
		const unsigned int kHash_ShowAnimB = 0xA0413973;
		const unsigned int kHash_ShowAnimC = 0xCBFD8F31;
		const unsigned int kHash_HideAnim = 0xFF5834F3;
	}

	HUDObject_GMRevive::HUDObject_GMRevive(unsigned int index)
		: HUDObject("GMRevive", index, kObjectID_GMRevive, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	void HUDObject_GMRevive::ShowObject()
	{
		// PlayObjectAnimByHash does not use the scene manager object, but it is still fetched before the call
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MONKEYBALL_REVIVE].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(object, kHash_ShowAnimA, kHash_ShowAnimB, kHash_ShowAnimC,
			PLAYBACK_LINEAR, -1, true);
	}

	void HUDObject_GMRevive::HideObject()
	{
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_MONKEYBALL_REVIVE].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(object, kHash_HideAnim, kHash_ShowAnimA, PLAYBACK_LINEAR, true);
	}

// 0x00714540 folded on PC with HUD::HUDObject_GMCentralTextString::Reset
	void HUDObject_GMRevive::Reset()
	{
		this->::HUD::HUDObject::Reset();
	}

// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
	void HUDObject_GMRevive::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}
}
