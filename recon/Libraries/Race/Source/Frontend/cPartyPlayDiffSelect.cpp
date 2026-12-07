// The party play difficulty (engine class) selection: the same "DIFFICULTY_SELECT" scene as the single
// race one, titled with the chosen party mode. Confirm goes on to the lobby, back to the party track
// select; online, losing the connection pops up a message and leaves to the net type selection.
// The scene's members (the class has two bases): the scene state, the pre / update / post update steps,
// "leave to the net type selection", "going back", the selected class, a ten character text, the highest
// selectable class, a timer, "the selected class was touched again". The k* names are descriptive.
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMouseMenuHelper.h"
#include "cPartyPlayChooseNetType.h"
#include "cPartyPlayDiffSelect.h"
#include "cPartyPlayGameModeSelect.h"
#include "cPartyPlayTrackSelect.h"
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
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

const unsigned int PPDiffMenuHelpHashes[4] = {
	Hash("HIGHLIGHT_GP_CCLASS"),
	Hash("HIGHLIGHT_GP_BCLASS"),
	Hash("HIGHLIGHT_GP_ACLASS"),
	Hash("HIGHLIGHT_GP_ASCLASS")
};  // 0x00C56BC4

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Open = 1,
		kPreStep_Opening = 2
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input.
	enum
	{
		kStep_Input = 0
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kTextSize = 10;
}

// the lost connection pop-up's callback (shared by the party play screens): leave to the net type
// selection
void PartyPlay_LostConnectionPopupCallback(void* data, int)            // 0x0086ABD0
{
	if (data != 0)
	{
		::cPartyPlayDiffSelect* const scene = static_cast<::cPartyPlayDiffSelect*>(data);
		scene->m_leaveToNetType = true;
		scene->NextState();
	}
}

cPartyPlayDiffSelect::cPartyPlayDiffSelect()
{
	m_leaveToNetType = false;
	m_goBack = false;
	m_pText = new CSizedStringGen(kTextSize);
	m_selected = g_ASNProfile->m_difficulty;
	m_maxSelection = 3;
}

void cPartyPlayDiffSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	const TrackInfo* const track = ::cPartyPlayTrackSelect::GetSelectedTrack();
	if (track != 0)
	{
		::c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
		islands->AttachAssetsForNavigation(islands->GetAssetByDisplayName(track->m_pDisplayName),
			::c3dManager::kNoAsset);
	}
}

void cPartyPlayDiffSelect::PostUpdate()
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
		if (m_goBack)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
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

void cPartyPlayDiffSelect::Finish()
{
	if (m_leaveToNetType)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayChooseNetType", new ::cPartyPlayChooseNetType(), 3);
		return;
	}
	if (m_goBack)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayTrackSelect", new ::cPartyPlayTrackSelect(), 3);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
}

void cPartyPlayDiffSelect::OverrideInfo()
{
	const unsigned int mode = cPartyPlayGameModeSelect::m_uiModeSelectedHash;
	if (mode == Hash("SingleRace"))
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_1"), Hash("MENUSCENE"));
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_Race.tga"), Hash("MENUSCENE"));
		ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_RACE_INFO"), Hash("MENUSCENE"));
	}
	else
	{
		if (mode == Hash("BattleArena"))
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_18"), Hash("MENUSCENE"));
			ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_BattleArena.tga"), Hash("MENUSCENE"));
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_BATTLE_RACE_INFO"), Hash("MENUSCENE"));
		}
		if (mode == Hash("BattleRace"))
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_17"), Hash("MENUSCENE"));
			ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_BattleRace.tga"), Hash("MENUSCENE"));
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_BATTLE_RACE_INFO"), Hash("MENUSCENE"));
		}
		if (mode == Hash("CrazyConga"))
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_8"), Hash("MENUSCENE"));
			ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_CrazyConga.tga"), Hash("MENUSCENE"));
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_CRAZY_CONGA_INFO"), Hash("MENUSCENE"));
		}
		if (mode == Hash("CaptureTheChao"))
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_7"), Hash("MENUSCENE"));
			ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_CaptureTheChao.tga"), Hash("MENUSCENE"));
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_CAPTURE_THE_CHAO_INFO"), Hash("MENUSCENE"));
		}
		if (mode == Hash("BoostRace"))
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), Hash("PLAYLIST_19"), Hash("MENUSCENE"));
			ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), Hash("GameMode_BoostRace.tga"), Hash("MENUSCENE"));
			ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), Hash("MODE_BOOST_RACE_INFO"), Hash("MENUSCENE"));
		}
	}
	switch (m_selected)
	{
	case ::kClass_C:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_Generic_Bronze.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_B:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_Generic_Silver.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_A:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_Generic_Gold.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_AllStar:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_Generic_AllStar.tga"), Hash("MENUSCENE"));
		break;
	}
}

cPartyPlayDiffSelect::~cPartyPlayDiffSelect()
{
	delete m_pText;
}

void cPartyPlayDiffSelect::SetDifficulty(unsigned int move, bool arrived)
{
	char from[50];
	char to[50];
	if (move == 0)
	{
		// just show the current class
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
	OverrideInfo();
	ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\FLARE_MEDAL"), Hash("KEYFRAME_22"), Hash("KEYFRAME_21"),
		PLAYBACK_LINEAR, true);
}

void cPartyPlayDiffSelect::PreUpdate()
{
	m_reselected = false;
	if (m_preUpdateStep == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Open;
	}
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		ToolSceneManager()->CreateScene(Hash("DIFFICULTY_SELECT"), true, 0);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\WORLD_TOUR_PANEL"), true);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_PANEL"), true);
		OverrideInfo();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"),
			PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("TITLE_DIFFICULTY_SELECT"), Hash("SELECTDIFFICULTY"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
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
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), PPDiffMenuHelpHashes[m_selected], true, 3, false, "{A}",
			Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		Setup3dScene();
		m_timer = 0.0f;
		m_preUpdateStep = kPreStep_Opening;
	}
	if (m_preUpdateStep == kPreStep_Opening)
	{
		m_timer =
			SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_timer;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			// wait for the previous screen's announcement (at most four seconds)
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

void cPartyPlayDiffSelect::Update()
{
	if (m_updateStep != kStep_Input || cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	if (!cPartyPlayChooseNetType::m_bIsLocal && !PartyManager::IsNetworkAvailableForAll(false))
	{
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"),
			PartyPlay_LostConnectionPopupCallback, this,
			0xFFFFFFFF, 0, 0, 0xFFFFFFFF, 0) != 0)
		{
			m_updateStep = ::cFrontEndScene::kStep_PopUp;
			return;
		}
	}
	const unsigned int pad = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((pad & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (g_ASNProfile->m_allStarClass == 0 && m_selected == kClass_AllStar)
		{
			return;
		}
		g_ASNProfile->m_difficulty = m_selected;
		if (m_selected <= kClass_AllStar)
		{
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
		}
		PlaySound(kSound_Select, OutputRouting_Main);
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
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(PPDiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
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
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(PPDiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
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

void cPartyPlayDiffSelect::TouchMenu_AreaPressed(unsigned int area)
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
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(PPDiffMenuHelpHashes[m_selected], Hash("MENUSCENE"));
	SetDifficulty(previous < area ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left, false);
	PlaySound(kSound_Navigate, OutputRouting_Main);
}

void cPartyPlayDiffSelect::MouseMenu_AreaClicked(unsigned int area)
{
	m_reselected = true;
	TouchMenu_AreaReleased(area);
}

// 0x008CA3D0 folded into cGrandPrixDiffSelect::ClearData on PC (identical code)
void cPartyPlayDiffSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("DIFFICULTY_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}

// 0x008CCB20 folded into cSingleRaceDiffSelect::TouchMenu_AreaReleased on PC (identical code)
void cPartyPlayDiffSelect::TouchMenu_AreaReleased(unsigned int area)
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
	if (m_selected <= kClass_AllStar)
	{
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
	}
	PlaySound(kSound_Select, OutputRouting_Main);
	NextState();
}
