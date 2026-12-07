// The "eliminated" game mode's HUD element: object row 0x1DC, with a 0x40 byte string buffer that starts empty.
// InitStringGen (the CSizedStringGen constructor: the vtable, two zeroed words, the size and a buffer
// from the global allocator) and kObjectID_Eliminated are descriptive.
#include "CSizedStringGen.h"
#include "HUDObject_GMEliminated.h"
#include "HUDObjectNames.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "CSizedStringGen.inl"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeConga.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMShinobi.h"
#include "HUDTextObject.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kStringSize = 0x40;
	}

	HUDObject_GMEliminated::HUDObject_GMEliminated(unsigned int index)
		: HUDObject("GMEliminated", index, HUD::HUD_OBJ_RESULT_OVERLAY,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END),
		m_text(kStringSize)
	{
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	HUDObject_GMEliminated::~HUDObject_GMEliminated()
	{
	}

	void HUDObject_GMEliminated::Reset()
	{
		HUDObject::Reset();
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

// SetText: the eliminated banner's text (HUD object row 0x1DD).
	void HUDObject_GMEliminated::SetText(unsigned int text)
	{
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_WINNER_TEXT].m_hashes[static_cast<unsigned int>(m_viewColumn)];
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(object, text);
	}

// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
	void HUDObject_GMEliminated::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}
}
