// (ClearData is cLicenceStickerGrid's.)
// Puts the sticker chosen in cLicenceStickerGrid on one of the licence's three panels: left / right pick
// the panel (m_uiSelectedPos, 0..2), {A} stores the sticker in the profile (and tells the lobby), {B}
// goes back to the grid.
// Members as in cLicenceStickerGrid: go back, the mouse menu helper, the touch menu helper, the area
// list, the single-touch tracker.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "Libraries/Race/Source/SoftResetManager.h"

#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLicence.h"
#include "cLicenceStickerAssign.h"
#include "cLicenceStickerGrid.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include <new>
#include <stdio.h>
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cLicenceStickerAssign::m_uiSelectedPos = 1u;                // 0x00BB3C50

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kNumStickersShown = 0x78;    // 100 and the 20 DLC ones
}

// 8 left, 0x10 right, 0 just show the cursor
void cLicenceStickerAssign::HandleMovement(unsigned int direction)
{
	if (direction != 0)
	{
		if (direction == 8)
		{
			if (m_uiSelectedPos != 0)
			{
				--m_uiSelectedPos;
			}
		}
		else if (m_uiSelectedPos != 2)
		{
			++m_uiSelectedPos;
		}
	}
	{
		char key[50];
		sprintf_s(key, 0x32, "POS_%d", cLicenceStickerAssign::m_uiSelectedPos + 1);
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		scenes->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKER_PANNEL_PREVIEWW"), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
	}
}

void cLicenceStickerAssign::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		{
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const unsigned int endHash = Hash("ANIM_ON_START");
			const unsigned int startHash = Hash("ANIM_ON_END");
			scenes->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKER_PREVIEW"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		m_touchHelper.Stop(false);
		m_mouseHelper.Stop();
		m_areas.ResetAreaStates();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("STICKER_GRID\\STICKER_PREVIEW")))
	{
		NextState();
	}
}

// the licence's three panels and the sticker to place
void cLicenceStickerAssign::OverrideStickers()
{
	char object[50];
	char texture[50];
	for (unsigned int panel = 0; panel < 3; ++panel)
	{
		const unsigned int sticker = g_ASNProfile->m_stickers[panel];
		if (sticker < kNumStickersShown)
		{
			sprintf_s(texture, 0x32, "PH_Large_%d.tga", sticker + 1);
			sprintf_s(object, 0x32, "STICKER_GRID\\STICKER_PANNEL_%d", panel + 1);
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			scenes->SetNewTexture(Hash(object), Hash(texture), Hash("LICENCE"));
		}
		else
		{
			sprintf_s(object, 0x32, "STICKER_GRID\\STICKER_PANNEL_%d", panel + 1);
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			scenes->SetNewTexture(Hash(object), Hash("PH_Large_Empty.tga"), Hash("LICENCE"));
		}
	}
	sprintf_s(texture, 0x32, "PH_Large_%d.tga", (cLicenceStickerGrid::m_uiSelectedPage * kPerPage + cLicenceStickerGrid::m_uiSelectedPos) + 1);
	SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	scenes->SetNewTexture(Hash("STICKER_GRID\\PREVIEW_STICKER"), Hash(texture), Hash("LICENCE"));
}

// back to the licence once placed, else back to the grid
void cLicenceStickerAssign::Finish()
{
	if (!m_goBack)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", new ::cLicence(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicenceStickerGrid", new ::cLicenceStickerGrid(), 3);
}

void cLicenceStickerAssign::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("STICKER_GRID"), true, 0);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash("STICKER_GRID\\STICKER_UNLOCK"), true);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash("STICKER_GRID\\STICKERS_GRID"), true);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash("STICKER_GRID\\POINTER_AREAS"), true);
		{
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const unsigned int endHash = Hash("ANIM_ON_END");
			const unsigned int startHash = Hash("ANIM_ON_START");
			scenes->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKERS_PREVIEW"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		const StickerInfo* const info = &GameDatabase::m_pStickerInfo[(cLicenceStickerGrid::m_uiSelectedPage * kPerPage + cLicenceStickerGrid::m_uiSelectedPos)];
		if (info != 0)
		{
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const unsigned int table = Hash("STICKERS");
			scenes->ChangeTextObjectString(Hash("STICKER_GRID\\STICKER_NAME"), info->m_nameHash, table);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("STICKER_GRID\\BACKTEXT"), 0, 0, 0, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("STICKER_GRID\\SELECTTEXT"), 0, 0, 0, false);
		::cTouchAreaList* const areas = &m_areas;
		areas->Clear();
		areas->AddAreas(const_cast<char*>("STICKER_GRID\\STICKER_PANNEL_%d"), 0xFF00, 1,
			::cTouchMenuArea::AreaType_Touch, 3, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\BUTTON_POINTER_RIGHT"), ::cFrontEndManager::Button_Cancel, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("STICKER_GRID\\BUTTON_POINTER_LEFT"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_mouseHelper.m_pListener = this;
		m_mouseHelper.m_pAreas = areas;
		m_mouseHelper.SetDefaultMouse();
		::cTouchMenuHelper* const touch = &m_touchHelper;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->m_pAreas = areas;
		touch->m_pTracker = &m_tracker;
		touch->Start();
		OverrideStickers();
		{
			char key[50];
			sprintf_s(key, 0x32, "POS_%d", cLicenceStickerAssign::m_uiSelectedPos + 1);
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			scenes->PlayObjectAnimByHash(Hash("STICKER_GRID\\STICKER_PANNEL_PREVIEWW"), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
		}
		m_preUpdateStep = kPreStep_Opening;
	}
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("STICKER_GRID\\STICKERS_PREVIEW")))
	{
		NextState();
	}
}

void cLicenceStickerAssign::Update()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(::cFrontEndManager::kNetMode_Lobby, true) != ::cFrontEndManager::kNetFlow_Continue)
	{
		NextState();
		return;
	}
	// (the integer 1 means "update even with a popup up")
	m_mouseHelper.Update(1);
	m_touchHelper.Update(true);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (buttons & ::cFrontEndManager::Button_Accept)
	{
		g_ASNProfile->m_stickers[m_uiSelectedPos] = (cLicenceStickerGrid::m_uiSelectedPage * kPerPage + cLicenceStickerGrid::m_uiSelectedPos);
		if (Network_IsJoinedGame())
		{
			const unsigned int third = g_ASNProfile->m_stickers[2];
			const unsigned int second = g_ASNProfile->m_stickers[1];
			const unsigned int first = g_ASNProfile->m_stickers[0];
			Network_SetLocalStickers(static_cast<unsigned int>(PartyManager::GetMasterMember()), first, second, third);
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash("STICKER_GRID\\STICKER_PANNEL_PREVIEWW"), true);
		OverrideStickers();
		PlaySound(kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Cancel)
	{
		m_goBack = 1;
		PlaySound(kSound_Back, OutputRouting_Main);
		NextState();
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Left)
	{
		HandleMovement(8);
		return;
	}
	if (buttons & ::cFrontEndManager::Button_Right)
	{
		HandleMovement(0x10);
	}
}

// a panel (id 0xFF00 + panel): the selected one is chosen, another one selected
void cLicenceStickerAssign::TouchMenu_AreaPressed(unsigned int id)
{
	const unsigned int group = id >> 8;
	id &= 0xFF;
	if (group != 0xFF)
	{
		return;
	}
	if (id != m_uiSelectedPos)
	{
		m_uiSelectedPos = id;
		HandleMovement(0);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
}

cLicenceStickerAssign::cLicenceStickerAssign()
{
	m_goBack = 0;
}

cLicenceStickerAssign::~cLicenceStickerAssign()
{
	// the members go: the area list, the touch helper and the mouse helper
}

// (the ClearData body is cLicenceStickerGrid's; repeated here so the class is complete)
void cLicenceStickerAssign::ClearData()
{
	ToolSceneManager()->KillScene(Hash("STICKER_GRID"));
	if (SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
	{
		ToolSceneManager()->KillScene(Hash("LICENCEBKG"));
	}
}
