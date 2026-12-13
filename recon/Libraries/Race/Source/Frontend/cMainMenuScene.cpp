#include "Libraries/Race/Source/Audio_Announcer.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeDebugRenderManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMatchMakingMenu.h"
#include "cMenuHelper.h"
#include "cOptions.h"
#include "cPartyPlayChooseNetType.h"
#include "cProgressUnlockHelpers.h"
#include "cTitleScreen.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/PopupHelper_functions.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "cLicence.h"
#include "cPartyMenu.h"
#include "c3dManagerAssetInfo.h"
#include "SeCore/Common/SeClockManager.h"
#include "cGrandPrixSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cWorldTourChapterSelect.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include <new>

// The main menu: career, matchmaking, party play and options on the four-icon menu helper; each entry
// shows whether something new waits behind it. m_uiSelectedPos is the highlighted entry with a help text
// hash per entry; a flag says the scene is left backwards (to the title screen), a touch "progress"
// request is kept, and the asset shown by the asset viewer is kept.
// The constructor and the per-frame input: the four entries (matchmaking first asks to sign in), back
// to the title screen, the licence, the announcer's prompt after 30 idle seconds, a cheat popup, and the
// asset viewer's browsing of the 3D assets.

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them, the mode chosen.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1,
		kPreStep_Done = 3
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them, waiting for the transition.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1,
		kPostStep_Transition = 2
	};

	enum
	{
		kEntry_Career,
		kEntry_Matchmaking,
		kEntry_PartyPlay,
		kEntry_Options
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input; the cheat pop-up posted, shown; a PopupHelper
	// pop-up shown (nothing here sets it), played off.
	enum
	{
		kStep_Input = 0,
		kStep_Cheat = 10,
		kStep_CheatShown = 11,
		kStep_PopupShown = 12,
		kStep_PopupClosing = 13
	};
	const unsigned int kLastAsset = 54;
	const char* const kViewerLocator = "se_locator_position_01";

	// Not in the original: a test run's tour of the main menu (SartTestHooks::AutoMenu): every so many updates the
	// highlight steps right to the last entry, then left to the first, and so on. Nothing otherwise.
	unsigned int cMainMenuScene_TourPress(unsigned int selected)
	{
		static unsigned int s_updates = 0;
		static int s_right = 1;
		const unsigned int step = SartTestHooks::AutoMenu();
		if (step == 0 || ++s_updates % step != 0)
		{
			return 0;
		}
		if (selected >= kEntry_Options)
		{
			s_right = 0;
		}
		else if (selected == 0)
		{
			s_right = 1;
		}
		return s_right != 0 ? cFrontEndManager::Button_Right : cFrontEndManager::Button_Left;
	}
}

unsigned int cMainMenuScene::m_uiSelectedPos;  // 0x00C51AD0
unsigned int g_cMainMenuScene_helpText[4] =
{
	Hash("HIGHLIGHT_MAINMENU_CAREER"),
	Hash("HIGHLIGHT_MAINMENU_MATCH"),
	Hash("HIGHLIGHT_MAINMENU_PARTY"),
	Hash("HIGHLIGHT_MAINMENU_OPTIONS")
};  // 0x00C51B7C

bool g_MainMenuFrameFlag = true;  // 0x00BA1F50  cleared every frame of the main menu

cMainMenuScene::cMainMenuScene()
{
	m_signingIn = 0;
	SumoPlatform::GetInstance();
	m_leavingBackwards = false;
	m_unknown30 = 0;
	cLobby::m_bBeenToCharSelect = false;
	if (cFrontEndManager::m_bIsDemo == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyMenu", new ::cPartyMenu(), 50);
		cPartyMenu::m_Disabled = false;
	}
	m_viewerAsset = 0;
}

// the cheat popup (and the sign in flow) closing: the scene goes back to its normal update
void cMainMenuScene_OnCheatClosed(void* data, int)
{
	cMainMenuScene* const scene = static_cast<cMainMenuScene*>(data);
	if (scene != 0 && scene->m_updateStep == kStep_CheatShown)
	{
		scene->m_updateStep = kStep_Input;
	}
}

void cMainMenuScene::TouchMenu_Progress()
{
	if (m_updateStep == kStep_Input)
	{
		m_progressRequested = 1;
		return;
	}
	if (m_updateStep == kStep_PopupShown)
	{
		PopupHelper::PlayOffPopup();
		m_updateStep = kStep_PopupClosing;
	}
}

void cMainMenuScene::TouchMenu_SelectionChanged(unsigned int position)
{
	if (position != m_uiSelectedPos)
	{
		m_uiSelectedPos = position;
		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		bar->SetHelpText(g_cMainMenuScene_helpText[m_uiSelectedPos], Hash("MENUSCENE"));
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

void cMainMenuScene::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOff(m_leavingBackwards);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_leavingBackwards);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->Kill();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
		if (m_leavingBackwards == 0)
		{
			NextState();
		}
		else
		{
			m_postUpdateStep = kPostStep_Transition;
		}
	}
	if (m_postUpdateStep == kPostStep_Transition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		NextState();
	}
}

// opens the scene of the chosen entry, or goes back to the title screen
void cMainMenuScene::Finish()
{
	const char* name;
	cFrontEndScene* scene = 0;
	if (m_leavingBackwards != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillScene("cPartyMenu");
		GameManager::m_bPastTitleScreen = 0;
		GameManager::m_bPassingTitleScreen = 0;
		scene = new cTitleScreen();
		name = "cTitleScreen";
	}
	else
	{
		switch (m_uiSelectedPos)
		{
		case kEntry_Career:
			scene = new (kMemAlloc) cCareerMenu();
			name = "cCareerMenu";
			break;
		case kEntry_Matchmaking:
			SumoPlatform::GetInstance();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_Online;
			cLobby::m_bBeenToCharSelect = false;
			scene = static_cast<cFrontEndScene*>(new (kMemAlloc) cMatchMakingMenu());
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMatchMakingMenu", scene, 3);
			cPartyPlayChooseNetType::m_bIsLAN = false;
			return;
		case kEntry_PartyPlay:
			scene = new (kMemAlloc) cPartyPlayChooseNetType();
			name = "cPartyPlayChooseNetType";
			break;
		case kEntry_Options:
			scene = new (kMemAlloc) cOptions();
			name = "cOptions";
			break;
		default:
			return;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene(name, scene, 3);
}

void cMainMenuScene::Update()
{
	if (m_updateStep == kStep_Input)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
		if (cLicence::m_bTriggeredLicence || m_updateStep != kStep_Input)
		{
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->UpdateTouchpad();
		if (m_state != kSceneState_Update)
		{
			return;
		}
		const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice)
			| cMainMenuScene_TourPress(m_uiSelectedPos);  // not in the original: a test run's tour
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		if (m_signingIn != 0 && !(platform->m_pPlatform->m_signingIn != 0))
		{
			SumoPlatform::GetInstance();
			m_signingIn = 0;
		}
		if (platform->m_pPlatform->m_signingIn != 0)
		{
			return;
		}
		const bool viewer = cFrontEndManager::m_bIsAssetViewer != 0;
		SlInputDevice* const device = SlInput::GetInputDevice(cFrontEndManager::m_MasterPlayerDevice);
		if (device != 0 && device->IsChannelDown(1, 0x400) && device->IsChannelDown(1, 0x10))
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
		}
		else if ((buttons & cFrontEndManager::Button_Accept) != 0 || m_progressRequested != 0)
		{
			// an entry chosen: matchmaking needs the network (or the sign in flow first)
			m_progressRequested = 0;
			if (m_uiSelectedPos == kEntry_Matchmaking && !PartyManager::IsNetworkAvailableForAll(false))
			{
				if (PartyManager::SignInFlow(PartyManager::kFlow_Party, false, cMainMenuScene_OnCheatClosed) == PartyManager::kSignIn_Started)
				{
					m_signingIn = 1;
				}
				return;
			}
			if (!viewer)
			{
				switch (m_uiSelectedPos)
				{
				case 0:
					Announcer::PlayAnnouncerShout(HASH_Mode_Career, 0, 0, 2000);
					break;
				case 1:
					Announcer::PlayAnnouncerShout(HASH_Matchmaking, 0, 0, 2000);
					break;
				case 2:
					Announcer::PlayAnnouncerShout(HASH_CustomGame, 0, 0, 2000);
					break;
				case 3:
					Announcer::PlayAnnouncerShout(HASH_Options, 0, 0, 2000);
					break;
				}
				m_idleTime = 0.0f;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				NextState();
			}
		}
		else if ((buttons & cFrontEndManager::Button_Right) != 0)
		{
			if (!viewer)
			{
				if (m_uiSelectedPos < kEntry_Options)
				{
					m_uiSelectedPos += 1;
					m_idleTime = 0.0f;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_cMainMenuScene_helpText[m_uiSelectedPos], Hash("MENUSCENE"));
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, true, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
			}
			else
			{
				// the asset viewer: the next asset
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetNodeRotation(kViewerLocator, 0.0f);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
				const unsigned int asset = m_viewerAsset;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(asset, asset != kLastAsset ? asset + 1 : 0);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(true);
				const unsigned int next = asset + 1;
				m_viewerAsset = next != kLastAsset + 1 ? next : 0;
			}
		}
		else if ((buttons & cFrontEndManager::Button_Left) != 0)
		{
			if (!viewer)
			{
				if (m_uiSelectedPos != 0)
				{
					m_uiSelectedPos -= 1;
					m_idleTime = 0.0f;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_cMainMenuScene_helpText[m_uiSelectedPos], Hash("MENUSCENE"));
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, false, false);
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				}
			}
			else
			{
				// the asset viewer: the previous asset
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetNodeRotation(kViewerLocator, 0.0f);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
				const int asset = static_cast<int>(m_viewerAsset);
				const int previous = asset - 1 < 0 ? static_cast<int>(kLastAsset) : asset - 1;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(static_cast<unsigned int>(previous), static_cast<unsigned int>(asset));
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(false);
				m_viewerAsset = asset - 1 < 0 ? static_cast<int>(kLastAsset) : asset - 1;
			}
		}
		else if ((buttons & (cFrontEndManager::Button_Up | cFrontEndManager::Button_Down)) != 0)
		{
		}
		else if ((buttons & cFrontEndManager::Button_LeftShoulder) != 0)
		{
			if (viewer)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->RotateNode(kViewerLocator, 0.1f);
			}
		}
		else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
		{
			if (!viewer)
			{
				m_leavingBackwards = true;
				m_idleTime = 0.0f;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
				NextState();
			}
		}
		else if ((buttons & cFrontEndManager::Button_Y) != 0)
		{
			if (!viewer)
			{
				m_idleTime = 0.0f;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				cLicence::SetLicenceType(false, 0);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
		}
		else if (!viewer)
		{
			m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
			if (m_idleTime > kIdlePromptTime)
			{
				Announcer::PlayAnnouncerShout(HASH_Mode_Select, 0, 0, 2000);
				m_idleTime = 0.0f;
			}
		}
	}

	if (m_updateStep == kStep_Cheat)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kCHEAT"), cMainMenuScene_OnCheatClosed, this, -1, 0, 0, -1, 0);
		cFrontEndManager::m_bIsCheatOn = 1;
		m_updateStep = kStep_CheatShown;
	}
	if (cFrontEndManager::m_bIsAssetViewer != 0)
	{
		// the asset viewer: the asset's entity name on screen (the debug renderer's text)
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
		const SlColourRGBA colour(0xFFFFFFFFu);
		const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(80.0f, 200.0f, 0.0f, 0.0f);
		const c3dManagerAssetInfo info = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetInfo(m_viewerAsset);
		SeDebugRenderManager* const debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
		debug->Text2D(position, info.m_entity, colour, 1, 2.0f, 2.0f);
	}
	g_MainMenuFrameFlag = false;
	m_progressRequested = 0;
}

void cMainMenuScene::PreUpdate()
{
	m_progressRequested = 0;
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_None;
		cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		header->SetDetails(Hash("MENUSCENE"), Hash("MAIN_MENU"), Hash("SUBHEADER_MAINMENU"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ShowTitleScreenIslands(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}

		// something new behind career (tracks, world tour events, grand prix) or party play
		// (game modes, grand prix)
		const int newTracks = static_cast<int>(FeGameDatabaseHelpers::GetNewNoneArenaTracks().size());
		const int newEvents = static_cast<int>(FeGameDatabaseHelpers::GetAllNewWTChaptersEvents().size());
		const int newGPs = static_cast<int>(FeGameDatabaseHelpers::GetNewGPs().size());
		const unsigned int careerNew = newGPs + newEvents + newTracks != 0;
		const int newModes = static_cast<int>(FeGameDatabaseHelpers::GetAllNewGameModes().size());
		const unsigned int partyNew = newModes + newGPs != 0;
		if (cFrontEndManager::m_bIsAssetViewer == 0)
		{
			cMenuHelper* const menu = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu;
			cMenuHelper::SetDetails(menu, 4, m_uiSelectedPos,
				careerNew, careerNew, 1, Hash("Main_Career.tga"), Hash("CAREER"),
				0, 0, 1, Hash("Main_Matchmaking.tga"), Hash("MATCHMAKING"),
				partyNew, partyNew, 1, Hash("Main_PartyPlay.tga"), Hash("PARTYPLAY"),
				0, 0, 1, Hash("Main_Options.tga"), Hash("OPTIONS"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HideExtraButtonText();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pTouchListener = this;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pMouseListener = this;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOn();
			cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			bar->SetText(Hash("MENUSCENE"), g_cMainMenuScene_helpText[m_uiSelectedPos], true, 3, false, "{A}",
				Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		}
		else
		{
			cMenuHelper::SetDetails(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu, 0, 0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HideExtraButtonText();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(m_viewerAsset, m_viewerAsset + 1);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetActiveCamera(0, "se_animator_frontend_shotcam", "se_camera_frontend_shotcam");
		}
		m_preUpdateStep = kPreStep_Opening;
	}
	if (m_preUpdateStep == kPreStep_Opening && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		Announcer::PlayAnnouncerShout(HASH_Mode_Select, 0, 0, 2000);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		// Alex Kidd is always unlocked; his Genesis pack mod comes with the special unlock
		RacerInfo* const alexKidd = GameDatabase::GetRacer("alexkidd");
		if (::cProgressUnlockHelpers::HaveWeUnlockedSpecialMod(Hash("GenesisPackMod")))
		{
			alexKidd->m_unlockedMods |= RacerInfo::kMod_Super;
		}
		alexKidd->m_unlocked = true;
		m_preUpdateStep = kPreStep_Done;
	}
	if (m_preUpdateStep == kPreStep_Done)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
		NextState();
	}
}

// 0x008C6AA0
void cMainMenuScene::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
}

cMainMenuScene::~cMainMenuScene()
{
}
