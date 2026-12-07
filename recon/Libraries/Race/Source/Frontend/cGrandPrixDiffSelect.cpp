#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "GPEventInfo.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixDiffSelect.h"
#include "cGrandPrixSelect.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SlMemory/Common/SlMemory.h"
#include <stdio.h>
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include <float.h>
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int DiffMenuHelpHashes[4] =
{
	Hash("HIGHLIGHT_GP_CCLASS"),
	Hash("HIGHLIGHT_GP_BCLASS"),
	Hash("HIGHLIGHT_GP_ACLASS"),
	Hash("HIGHLIGHT_GP_ASCLASS")
};    // 0x00C56B0C
// the locators the events' assets attach to (by event)
namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Open = 1,
		kPreStep_Opening = 2
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const char* gLocators[4] =
	{
		"se_locator_difficulty_01_position_01",
		"se_locator_difficulty_01_position_02",
		"se_locator_difficulty_01_position_03",
		"se_locator_difficulty_01_position_04"
	};    // 0x00BB3390

	const unsigned int kShortTextSize = 10;
	const unsigned int kBestTimeTextSize = 30;
}

cGrandPrixDiffSelect::cGrandPrixDiffSelect()
{
	m_goBack = false;
	m_pShortText = new CSizedStringGen(kShortTextSize);
	m_pBestTimeText = new CSizedStringGen(kBestTimeTextSize);
	m_selected = g_ASNProfile->m_difficulty;
	m_maxSelection = 3;
}

// a click on an area (the IMouseMenu override): the selected class counts as touched again and the area
// is released as for a touch
void cGrandPrixDiffSelect::MouseMenu_AreaClicked(unsigned int area)
{
	m_reselected = true;
	TouchMenu_AreaReleased(area);
}

void cGrandPrixDiffSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetActiveCamera("se_entity_island_difficulty_cam_1", "se_animator_island_difficulty_cam_1",
		"se_camera_island_difficulty_cam_1");
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	if (m_pGrandPrix == 0)
	{
		return;
	}
	// the cup's event islands on the difficulty camera's locators
	for (unsigned int i = 0; i < m_pGrandPrix->m_numEvents; ++i)
	{
		const unsigned int asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByLocation(
			static_cast<unsigned int>(m_pGrandPrix->m_events[i].m_track));
		if (asset != ::c3dManager::kNoAsset)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAsset(gLocators[i], asset);
		}
	}
}

void cGrandPrixDiffSelect::TouchMenu_AreaReleased(unsigned int area)
{
	if (area != m_selected || !m_reselected || m_state != kSceneState_Update)
	{
		return;
	}
	m_reselected = false;
	if (g_ASNProfile->m_allStarClass == 0 && m_selected == kClass_AllStar)
	{
		return;
	}
	g_ASNProfile->m_difficulty = m_selected;
	switch (m_selected)
	{
	case ::kClass_C:
		Announcer::PlayAnnouncerShout(HASH_Diffculty_C, 0, 0, 2000);
		break;
	case ::kClass_B:
		Announcer::PlayAnnouncerShout(HASH_Difficulty_B, 0, 0, 2000);
		break;
	case ::kClass_A:
		Announcer::PlayAnnouncerShout(HASH_Difficulty_A, 0, 0, 2000);
		break;
	case ::kClass_AllStar:
		Announcer::PlayAnnouncerShout(HASH_Difficulty_Sclass, 0, 0, 2000);
		break;
	}
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	NextState();
}

void cGrandPrixDiffSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		if (m_goBack)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"),
				PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"),
				PLAYBACK_LINEAR, false);
		}
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_goBack);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		m_postUpdateStep = kPostStep_Closing;
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

void cGrandPrixDiffSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("DIFFICULTY_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}

void cGrandPrixDiffSelect::Finish()
{
	if (!m_goBack)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCharacterSelectMulti", new ::cCharacterSelectMulti(), 3);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cGrandPrixSelect", new ::cGrandPrixSelect(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
}

cGrandPrixDiffSelect::~cGrandPrixDiffSelect()
{
	delete m_pShortText;
	delete m_pBestTimeText;
}

void cGrandPrixDiffSelect::DisplayInfo()
{
	FeGameDatabaseHelpers::GetGpBestPositionByIndex(cGrandPrixSelect::m_uiSelectedGP, m_selected);
	ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_COIN"), true);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("GRANDPRIX_DESC"), Hash("GOAL_TEXT"));
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_Race.tga"), Hash("MENUSCENE"));
	switch (m_selected)
	{
	case ::kClass_C:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int scene = Hash("MENUSCENE");
		scenes->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("GP_Coin_Bronze.tga"), scene);
		break;
	}
	case ::kClass_B:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int scene = Hash("MENUSCENE");
		scenes->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("GP_Coin_Silver.tga"), scene);
		break;
	}
	case ::kClass_A:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int scene = Hash("MENUSCENE");
		scenes->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("GP_Coin_Gold.tga"), scene);
		break;
	}
	case ::kClass_AllStar:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int scene = Hash("MENUSCENE");
		scenes->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("GP_Coin_AllStar.tga"), scene);
		break;
	}
	}
	const ::std::vector<GPInfo* > grandPrix = FeGameDatabaseHelpers::GetAllGPs();
	const GPInfo* const info = grandPrix[cGrandPrixSelect::m_uiSelectedGP];
	const ::std::vector<GPEventInfo* > events = FeGameDatabaseHelpers::GetAllGPEvents(info->m_nameHash);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), info->m_nameHash, Hash("MENUSCENE"));
	const float bestTime = FeGameDatabaseHelpers::GetGpBestTimeByIndex(cGrandPrixSelect::m_uiSelectedGP);
	if (bestTime < kNoTime)
	{
		char time[32];
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(bestTime, time, 0);
		sprintf_s(m_pBestTimeText->m_pBuffer, kBestTimeTextSize, "%s: %s",
			ToolSceneManager()->GetTextString(Hash("MENUSCENE"), Hash("BEST_TIME")), time);
	}
	else
	{
		sprintf_s(m_pBestTimeText->m_pBuffer, kBestTimeTextSize, "%s: --:--:--",
			ToolSceneManager()->GetTextString(Hash("MENUSCENE"), Hash("BEST_TIME")));
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_BEST_TIME_TITLE"),
		m_pBestTimeText);
}

void cGrandPrixDiffSelect::SetDifficulty(unsigned int move, bool arrived)
{
	char from[50];
	char to[50];
	if (move == 0)
	{
		const unsigned int selected = m_selected;
		if (selected == kClass_AllStar)
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_END", 3, 4);
		}
		else
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", selected + 1, selected + 2);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(from), PLAYBACK_LINEAR, true);
	}
	else
	{
		unsigned int last;
		unsigned int first;
		if (move == ::cFrontEndManager::Button_Right)
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", m_selected, m_selected + 1);
			first = m_selected;
			last = first;
		}
		else
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", m_selected + 2, m_selected + 1);
			last = m_selected;
			first = last + 2;
		}
		sprintf_s(to, 50, "%d_TO_%d_END", first, last + 1);
		if (arrived)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(to), Hash(to), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(to), PLAYBACK_LINEAR, true);
		}
	}
	ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\FLARE_MEDAL"), Hash("KEYFRAME_22"), Hash("KEYFRAME_21"),
		PLAYBACK_LINEAR, true);
	DisplayInfo();
}

void cGrandPrixDiffSelect::PreUpdate()
{
	m_reselected = false;
	if (m_preUpdateStep == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		m_preUpdateStep = kPreStep_Open;
	}
	if (m_preUpdateStep == kPreStep_Open)
	{
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		ToolSceneManager()->CreateScene(Hash("DIFFICULTY_SELECT"), true, 0);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\WORLD_TOUR_PANEL"), true);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\PARTY_PLAY_PANEL"), true);
		{
			const ::std::vector<GPInfo* > grandPrix = FeGameDatabaseHelpers::GetAllGPs();
			m_pGrandPrix = grandPrix[cGrandPrixSelect::m_uiSelectedGP];
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_TITLE_"),
				m_pGrandPrix->m_nameHash);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"),
				PLAYBACK_LINEAR, true);
			ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
			DisplayInfo();
			if (g_ASNProfile->m_allStarClass == 0)
			{
				// only three classes until the All-Star class is unlocked
				ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_POS"), Hash("3_OPTIONS"),
					Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\4_SELECT_ALL_STAR_CLASS"), true);
				m_maxSelection = 2;
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\C_BUTTON_SELECT"), 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\B_BUTTON_SELECT"), 1, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\A_BUTTON_SELECT"), 2, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\ALL_STAR_BUTTON_SELECT"), 3, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("TITLE_DIFFICULTY_SELECT"), Hash("SELECTDIFFICULTY"), 1, 0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), DiffMenuHelpHashes[m_selected], true, 3, false, "{A}",
				Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
			Setup3dScene();
			m_timer = 0.0f;
			m_preUpdateStep = kPreStep_Opening;
		}
	}
	if (m_preUpdateStep == kPreStep_Opening)
	{
		m_timer =
			SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_timer;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			if (!SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Is2DSoundPlaying(
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound, 0) ||
				m_timer > 4.0f)
			{
				SetDifficulty(0, true);
				Announcer::PlayAnnouncerShout(HASH_Difficulty_Select, 0, 0, 2000);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
				NextState();
			}
		}
	}
}

void cGrandPrixDiffSelect::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int pad = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((pad & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (g_ASNProfile->m_allStarClass == 0 && m_selected == kClass_AllStar)
		{
			return;
		}
		g_ASNProfile->m_difficulty = m_selected;
		switch (m_selected)
		{
		case ::kClass_C:
			Announcer::PlayAnnouncerShout(HASH_Diffculty_C, 0, 0, 2000);
			break;
		case ::kClass_B:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_B, 0, 0, 2000);
			break;
		case ::kClass_A:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_A, 0, 0, 2000);
			break;
		case ::kClass_AllStar:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_Sclass, 0, 0, 2000);
			break;
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	if ((pad & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_goBack = true;
		PlaySound(kSound_Back, OutputRouting_Main);
		NextState();
		return;
	}
	if ((pad & ::cFrontEndManager::Button_Right) != 0)
	{
		if (m_selected < m_maxSelection)
		{
			++m_selected;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(DiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
			SetDifficulty(::cFrontEndManager::Button_Right, false);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		return;
	}
	if ((pad & ::cFrontEndManager::Button_Left) != 0)
	{
		if (m_selected != 0)
		{
			--m_selected;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(DiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
			SetDifficulty(::cFrontEndManager::Button_Left, false);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		return;
	}
	if ((pad & ::cFrontEndManager::Button_Y) != 0)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", new (kMemAlloc) ::cLicence(), 0x37);
	}
}

void cGrandPrixDiffSelect::TouchMenu_AreaPressed(unsigned int area)
{
	if (area > m_maxSelection)
	{
		return;
	}
	const unsigned int previous = m_selected;
	m_reselected = false;
	if (previous == area)
	{
		m_reselected = true;
		return;
	}
	m_selected = area;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(DiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
	SetDifficulty(previous < area ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left, false);
	PlaySound(kSound_Navigate, OutputRouting_Main);
}
