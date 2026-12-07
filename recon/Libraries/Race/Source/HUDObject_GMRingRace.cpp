// The ring race game mode's lives display: five pieces (object rows 0x1D0..0x1D4); the first
// lives pieces get the "life" texture and the rest the "lost" texture (the second argument
// is not used).
//
// kTexture_Life / kTexture_Lost are name hashes whose strings
// are not known (which is which is read from the comparison with the remaining lives).
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeConga.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMRingRace.h"
#include "HUDObject_GMShinobi.h"
#include "HUDTextObject.h"
#include "HUDObjectNames.h"

namespace HUD
{
	namespace
	{
		const int kFirstLifeObject = 0x1D0;
		const int kLifePieces = 5;
		const unsigned int kTexture_Life = 0xE9A953EE;
		const unsigned int kTexture_Lost = 0x4822F89F;
	}

	HUDObject_GMRingRace::HUDObject_GMRingRace(unsigned int index)
		: HUDObject("GMRingRace", index, HUD::HUD_OBJ_RING_RACE,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END)
	{
	}

	void HUDObject_GMRingRace::SetLives(int lives, int unused)
	{
		if (m_on == 0)
		{
			return;
		}

		const int lifeObjects[kLifePieces] =
		{
			kFirstLifeObject, kFirstLifeObject + 1, kFirstLifeObject + 2, kFirstLifeObject + 3, kFirstLifeObject + 4
		};
		for (int i = 0; i < kLifePieces; ++i)
		{
			const unsigned int object = g_HUDObjectNames[lifeObjects[i]].m_hashes[m_viewColumn];
			SceneManager* const scene = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			if (i < lives)
			{
				scene->SetNewTexture(object, kTexture_Life);
			}
			else
			{
				scene->SetNewTexture(object, kTexture_Lost);
			}
		}
	}

// 0x00714540 folded on PC with HUD::HUDObject_GMCentralTextString::Reset
	void HUDObject_GMRingRace::Reset()
	{
		this->::HUD::HUDObject::Reset();
	}

// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
	void HUDObject_GMRingRace::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}
}
