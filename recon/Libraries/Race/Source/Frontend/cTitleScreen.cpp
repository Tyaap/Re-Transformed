#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "Libraries/Race/Source/User.h"
#include "cButtonBar.h"
#include "cFriendsMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMouseMenuHelper.h"
#include "cNetwork.h"
#include "cPartyMenu.h"
#include "cPartyPlayChooseNetType.h"
#include "cTitleScreen.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include "cSingleRaceTrackSelect.h"
#include "cStartGame.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cWorldTourSelectEvent.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame, the leaderboards set on the first boot, the
	// reset, the islands (or the island camera off on the first boot), the licence splash, the "TITLE_SCREEN" scene created,
	// waiting for it.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Leaderboard = 1,
		kPreStep_Reset = 2,
		kPreStep_Islands = 3,
		kPreStep_Splash = 4,
		kPreStep_Create = 5,
		kPreStep_Opening = 6
	};

	// Guessed: the names. The scene's steps in m_updateStep: waiting for start, the attract movie started, playing, the
	// save warning, the quit pop-up, leaving (the quit pop-up's yes), after the movie; the save warning pop-up is the
	// pop-up step.
	enum
	{
		kStep_Input = 0,
		kStep_AttractStart = 1,
		kStep_Attract = 2,
		kStep_SaveWarning = 3,
		kStep_QuitPopUp = 4,
		kStep_Leave = 5,
		kStep_MovieEnd = 9
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: leaving, the invite's sign in, the network flow,
	// joined, the scene killed, the memory card, waiting for it, the grads, quitting, waiting for the sign in.
	enum
	{
		kPostStep_Leave = 0,
		kPostStep_InviteSignIn = 1,
		kPostStep_NetworkFlow = 2,
		kPostStep_Joined = 3,
		kPostStep_KillScene = 5,
		kPostStep_MemoryCard = 6,
		kPostStep_MemoryCardWait = 7,
		kPostStep_Grads = 8,
		kPostStep_Quit = 9,
		kPostStep_SigningIn = 10
	};
}

// The title screen: the licence splash on the first boot, the islands, the "TITLE_SCREEN" scene
// with "press start" (any pad's start / accept, a tap on the box; back offers to quit), the attract
// movie after a minute, then the sign in and save warning flow; an accepted invite goes through the
// network flow to the lobby.

bool cTitleScreen::m_bFirstTime = true;  // 0x00B7D4A0  the licence splash is up

// "quit the game?": yes asks PostUpdate to leave (step 5 of Update), no goes back
void TitleScene_PopupCallBack(void* data, int answer)  // 0x00753170
{
	cFrontEndScene* const scene = static_cast<cFrontEndScene*>(data);
	if (scene == 0)
	{
		return;
	}
	switch (answer)
	{
	case 1:
		scene->m_updateStep = kStep_Leave;
		break;
	default:
		scene->m_updateStep = kStep_Input;
		break;
	}
}

// an invite: the network starts and PostUpdate runs the network flow
void cTitleScreen::InviteStart()
{
	Network_Init();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->SetNetworkState(cNetwork::kNetworkState_Start);
	m_netTime = 0.0f;
	m_postUpdateStep = kPostStep_NetworkFlow;
}

// after the save warning: on to the menus
void TitleScreen_PopupCallBack(void* data, int)
{
	cFrontEndScene* const scene = static_cast<cFrontEndScene*>(data);
	if (scene == 0 || scene->m_updateStep != cFrontEndScene::kStep_PopUp)
	{
		return;
	}
	SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
	if (user->GetStatus() != SumoUser::kStatus_NotSignedIn)
	{
		user->GetStatus();
	}
	scene->NextState();
}

// The sign in flow: it ended the title screen (back to the front end's reset), started the platform's
// sign in (wait in step 10), or found nothing to do (go on to the invites).
void cTitleScreen::SignIn()
{
	const int signIn = PartyManager::SignInFlow(PartyManager::kFlow_Party, false, 0);
	if (signIn == PartyManager::kSignIn_Stopped)
	{
		Network_ClearResetEvent();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending = 1;
		m_postUpdateStep = kPostStep_KillScene;
		return;
	}
	if (signIn == PartyManager::kSignIn_Started)
	{
		m_postUpdateStep = kPostStep_SigningIn;
		m_netTime = 0.0f;
		GameManager::m_bPastTitleScreen = 1;
		GameManager::m_bPassingTitleScreen = 1;
		return;
	}
	InviteStart();
}

// leaving: sign in (or the network flow for an invite), the memory card, the grads, or quitting
void cTitleScreen::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Leave)
	{
		if (m_byTap == 0)
		{
			m_postUpdateStep = kPostStep_KillScene;
			GameManager::m_bPassingTitleScreen = 1;
			return;
		}
		ToolSceneManager()->KillScene(Hash("TITLE_SCREEN"));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->m_bForward = 1;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		m_postUpdateStep = kPostStep_Quit;
		return;
	}
	if (m_postUpdateStep == kPostStep_InviteSignIn)
	{
		if (PartyManager::IsNetworkAvailableForAll(false))
		{
			InviteStart();
			return;
		}
		SignIn();
		return;
	}
	if (m_postUpdateStep == kPostStep_SigningIn)
	{
		if (SumoPlatform::GetInstance()->m_pPlatform->m_signingIn != 0)
		{
			return;
		}
		m_netTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_netTime;
		if (m_netTime < 1.0f)
		{
			return;
		}
		if (SumoPlatform::GetInstance()->m_pPlatform->m_signInResult != 1)
		{
			Network_ClearResetEvent();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending = 1;
			m_postUpdateStep = kPostStep_KillScene;
			return;
		}
		if (PartyManager::IsNetworkAvailableForAll(false))
		{
			InviteStart();
			return;
		}
		const char* text;
		if (!PartyManager::IsEveryoneSignedIn())
		{
			Network_ClearResetEvent();
			text = "kDIALOG_NETWORK_NOT_SIGNED_IN";
		}
		else
		{
			Network_ClearResetEvent();
			text = "kDIALOG_NOTGOLDENABLED";
		}
		m_postUpdateStep = kPostStep_KillScene;
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash(text), 0, 0, -1, 0, 0, -1, 1);
		return;
	}
	if (m_postUpdateStep > kPostStep_InviteSignIn && m_postUpdateStep < kPostStep_KillScene && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending != 0)
	{
		Network_ClearResetEvent();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(true);
		m_postUpdateStep = kPostStep_KillScene;
		return;
	}
	if (m_postUpdateStep == kPostStep_NetworkFlow)
	{
		m_netTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_netTime;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(cFrontEndManager::kNetMode_Lobby, false) != cFrontEndManager::kNetFlow_Continue)
		{
			NextState();
			return;
		}
		if (m_netTime > 1.0f)
		{
			SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
			if (user->IsOnline() == 0)
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), 0, 0, -1, 0, 0, -1, 1);
				Network_ClearResetEvent();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(true);
				m_postUpdateStep = kPostStep_KillScene;
				return;
			}
		}
		if (!(m_netTime > 1.0f) || Network_GetPadMask(false) != 0)
		{
			const unsigned int state = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->m_networkState;
			if (state == cNetwork::kNetworkState_Error)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
				NextState();
				return;
			}
			if (state == cNetwork::kNetworkState_NotFound)
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_MATCH_NOT_FOUND"), 0, 0, -1, 0, 0, -1, 1);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
				NextState();
				return;
			}
			if (state == cNetwork::kNetworkState_MatchFull)
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_MATCH_FULL"), 0, 0, -1, 0, 0, -1, 1);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
				NextState();
				return;
			}
			if (Network_IsJoinedGame())
			{
				m_postUpdateStep = kPostStep_Joined;
			}
			return;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_NOT_SIGNED_IN"), 0, 0, -1, 0, 0, -1, 1);
		Network_ClearResetEvent();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(true);
		m_postUpdateStep = kPostStep_KillScene;
		return;
	}
	if (m_postUpdateStep == kPostStep_Joined)
	{
		m_toLobby = 1;
		m_partyPlay = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->GetIsPartyPlayMode();
		NextState();
		return;
	}
	if (m_postUpdateStep == kPostStep_KillScene)
	{
		ToolSceneManager()->KillScene(Hash("TITLE_SCREEN"));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->m_bForward = 1;
		m_postUpdateStep = kPostStep_MemoryCard;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		return;
	}
	if (m_postUpdateStep == kPostStep_MemoryCard && SartTestHooks::AutoTitle() && SartTestHooks::SaveFile() == 0)
	{
		// test run: the profile is neither loaded nor saved, so the player's save is left alone (with SART_SAVEFILE
		// it is loaded as usual, from that copy)
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_fileSystem.m_haveSave = 0;
		m_postUpdateStep = kPostStep_MemoryCardWait;
		return;
	}
	if (m_postUpdateStep == kPostStep_MemoryCard)
	{
		if (cFrontEndManager::m_bIsDemo == 0)
		{
			const SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
			// (not in the original: a test run's copy of the save loads for a guest too, Steam off: SART_SAVEFILE)
			if (user->m_pImpl->m_guest && SartTestHooks::SaveFile() == 0)
			{
				// a guest: no autosave
				SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_fileSystem.m_haveSave = 0;
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("KDIALOG_GUEST_AUTOSAVE_WARNING"), 0, 0, -1, 0, 0, -1, 1);
				m_postUpdateStep = kPostStep_MemoryCardWait;
				return;
			}
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoLoad();
		}
		m_postUpdateStep = kPostStep_MemoryCardWait;
		return;
	}
	if (m_postUpdateStep == kPostStep_MemoryCardWait)
	{
		if (cFrontEndManager::m_bIsDemo != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
			m_postUpdateStep = kPostStep_Grads;
			return;
		}
		if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state != SeMemoryCardManager::kState_Idle)
		{
			return;
		}
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending == 0)
		{
			g_ASNProfile->OnLoad();
			m_postUpdateStep = kPostStep_Grads;
			return;
		}
		// the network reset during the load: the title screen starts over
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_resetPending = 0;
		m_state = kSceneState_PreUpdate;
		m_updateStep = kStep_Input;
		m_preUpdateStep = kPreStep_Begin;
		m_postUpdateStep = kPostStep_Leave;
		return;
	}
	if (m_postUpdateStep == kPostStep_Grads)
	{
		if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			return;
		}
		if (!GetSceneManager()->IsSceneCreated(Hash("GRADS")))
		{
			GetSceneManager()->CreateScene(Hash("GRADS"), true, 0);
		}
		GetSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		if (Network_IsMatchInvite())
		{
			m_postUpdateStep = kPostStep_InviteSignIn;
			return;
		}
		NextState();
		return;
	}
	if (m_postUpdateStep == kPostStep_Quit && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Quit);
	}
}

// on to the main menu, or for an accepted invite the party menu and the lobby
void cTitleScreen::Finish()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->EnableSystem();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddListener();
	SoftResetManager::ms_pSE_RTTI_SINGLETON->EnablePolling();
	cPartyPlayChooseNetType::m_bIsLocal = false;
	m_bFirstTime = false;
	GameManager::m_bPastTitleScreen = 1;
	GameManager::m_bPassingTitleScreen = 1;
	if (m_toLobby == 0 && SartTestHooks::AutoRace())
	{
		// test run: a single race (all AI, see cStartGame::QuickRaceStart) instead of the main menu
		SartTestHooks::AutoRaceChoice(&cSingleRaceTrackSelect::m_uiSelectedSR, &cSingleRaceTrackSelect::m_uiSelectedSRTrack);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = 1;  // quick race
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cStartGame", new ::cStartGame(), 3);
		return;
	}
	if (m_toLobby == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = m_partyPlay != 0 ? 6 : 5;
	if (cFrontEndManager::m_bIsDemo == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyMenu", new ::cPartyMenu(), 50);
		cPartyMenu::m_Disabled = false;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
}

// steps 0..6: the pads' trackers, the friends board, the islands (or the licence splash and its
// loading on the first boot), then the title scene comes on with the start prompt and touch areas
void cTitleScreen::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_None;
		GameManager::m_bPastTitleScreen = 0;
		GameManager::m_bPassingTitleScreen = 0;
		GameManager::m_bSoftResetToTitle = 0;
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			SlGamepadMenu_Platform* const device = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[pad]);
			if (device == 0)
			{
				continue;
			}
			if (device->GetType() == SlInputDeviceType_Keyboard)
			{
				device->m_subPadActive[1] = 1;
			}
			else if (device->GetType() == SlInputDeviceType_Gamepad)
			{
				device->m_subPadActive[0] = 1;
			}
		}
		m_preUpdateStep = kPreStep_Leaderboard;
	}
	if (m_preUpdateStep == kPreStep_Leaderboard)
	{
		if (m_bFirstTime)
		{
			cFriendsMenu::SetLeaderboard(LeaderboardMode_GrandPrix, 0);
		}
		m_preUpdateStep = kPreStep_Reset;
	}
	if (m_preUpdateStep == kPreStep_Reset)
	{
		m_unknown30 = 0;
		m_preUpdateStep = kPreStep_Islands;
	}
	if (m_preUpdateStep == kPreStep_Islands)
	{
		if (!m_bFirstTime)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ShowTitleScreenIslands(true);
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
			}
			m_preUpdateStep = kPreStep_Create;
		}
		else
		{
			const bool loading = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AreFrontendAssetsLoading()
				|| g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\Licence\\Licence")) == 1
				|| g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine")) == 1;
			if (loading)
			{
				return;
			}
			if (cFrontEndManager::m_bIsAssetViewer == 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(true);
				if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsDOFEnabled())
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableDOF();
				}
			}
			else
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
			}
			m_preUpdateStep = kPreStep_Splash;
		}
	}
	if (m_preUpdateStep == kPreStep_Splash && EmSumoToolNode::IsFadeActive() == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCESPLASH\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_TitleScreen, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Create;
	}
	if (m_preUpdateStep == kPreStep_Create)
	{
		if (!m_bFirstTime)
		{
			if (!ToolSceneManager()->IsSceneCreated(Hash("TITLE_SCREEN")))
			{
				ToolSceneManager()->CreateScene(Hash("TITLE_SCREEN"), true, 0);
			}
			ToolSceneManager()->ShowObject(Hash("TITLE_SCREEN\\MAINGROUP"), true);
			if (!ToolSceneManager()->IsSceneCreated(Hash("GRADS")))
			{
				ToolSceneManager()->CreateScene(Hash("GRADS"), true, 0);
			}
			ToolSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
		else
		{
			if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
			{
				return;
			}
			if (ToolSceneManager()->IsObjectAnimFinished(Hash("LICENCESPLASH\\MAINGROUP")) == 0 && !SartTestHooks::CutTitle())
			{
				return;
			}
			EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, eFaderOptions_OverEverything);
			ToolSceneManager()->KillScene(Hash("LICENCESPLASH"));
			{
				const SlStringT<char> splash("ui\\frontend\\LicenceSplash\\LicenceSplash");
				g_pResourceManager->UnloadResource(splash);
			}
			ToolSceneManager()->HideScene(Hash("LOADING_ANIM_SCENE"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
			ToolSceneManager()->CreateScene(Hash("TITLE_SCREEN"), true, 0);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TITLE_SCREEN\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LogoMain, OutputRouting_Main);
		Announcer::PlayAnnouncerShout(HASH_Title, 0, 0, 2000);
		m_preUpdateStep = kPreStep_Opening;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetInFrontEnd(true);
	}
	if (m_preUpdateStep == kPreStep_Opening && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		// a test run does not wait for the title to animate in
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("TITLE_SCREEN\\MAINGROUP")) == 0 && !SartTestHooks::CutTitle())
		{
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TITLE_SCREEN\\LOOP_GROUP"), Hash("LOOP_INIT"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		buttonBar->SetText(Hash("MENUSCENE"), 0, false, 1, false, "{B}", Hash("EXITGAME"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cTouchAreaList* const touchAreas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
		touchAreas->AddArea(Hash("TITLE_SCREEN\\BOX"), 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LogoSpindown, OutputRouting_Main);
		if (!PartyManager::IsNetworkAvailableForAll(false) && !SartTestHooks::AutoTitle())
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kSTEAM_NOT_RUNNING"), 0, this, -1, 0, 0, -1, 1);
		}
		NextState();
	}
}

// The given pad's menu device takes over the keyboard: when it is the keyboard the other pads just
// drop theirs; otherwise the other pads that are not keyboards drop theirs and it takes the first
// keyboard (none without one). Either way it is marked.
void cTitleScreen::SelectInputDevice(unsigned int pad)
{
	SlGamepadMenu_Platform* const device = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[pad]);
	if (device != 0 && device->GetType() == SlInputDeviceType_Keyboard)
	{
		for (unsigned int other = 0; other < 4; ++other)
		{
			if (other != pad && g_InputDevicesByPad[other] != 0)  // not in the original: the null test
			{
				static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[other])->SetKeyboard(0);
			}
		}
		device->m_subPadActive[1] = 1;
		return;
	}
	for (unsigned int other = 0; other < 4; ++other)
	{
		if (other != pad)
		{
			SlGamepadMenu_Platform* const menu = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[other]);
			if (menu != 0 && menu->GetType() != SlInputDeviceType_Keyboard)  // not in the original: the null test
			{
				menu->SetKeyboard(0);
			}
		}
	}
	if (device == 0)  // not in the original: the test
	{
		return;
	}
	device->SetKeyboard(SlInput::m_Keyboard->size() != 0 ? (*SlInput::m_Keyboard)[0] : 0);
	device->m_subPadActive[1] = 1;
}

cTitleScreen::cTitleScreen()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 0;
	for (unsigned int i = 0; i < 5; ++i)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_randomCharacter[i] = 0;
	}
	m_toLobby = 0;
	cLicence::m_bTriggeredLicence = false;
	cFriendsMenu::m_bTriggeredFriends = false;
	m_time = 0.0f;
	m_unknown2C = 0.0f;
	m_byTap = 0;
	m_unknown1C = 0;
	m_partyPlay = 0;
	m_quitAsked = 0;
	cWorldTourSelectEvent::m_bGoToChapterSelect = false;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_listenerOnCamera = 1;
	SoftResetManager::ms_pSE_RTTI_SINGLETON->DisablePolling();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->RemoveListener();
	SoftResetManager::ms_pSE_RTTI_SINGLETON->DisableSystem();
	SumoPlatform::GetInstance();
	const unsigned int state = AudioGameSyncs::GetGameState(AudioState_Frontend);
	SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), state);
	g_ASNProfile->Reset();
}

// waits for start (any pad's start or accept, an invite), the quit pop-up on back, the attract
// movie after a minute idle; the chosen pad becomes the master player
void cTitleScreen::Update()
{
	static bool triggered_movie = false;  // 0x00BE238C
	const int current = m_updateStep;
	MoviePlayer2::Update();
	if (current == kStep_AttractStart)
	{
		// the attract movie starts once the screen has faded
		if (EmSumoToolNode::IsFadeActive() != 0)
		{
			return;
		}
		MoviePlayer2::Initialise(true);
		MoviePlayer2::PlayMovie("drifting", false);
		m_time = 0.0f;
		triggered_movie = false;
		ToolSceneManager()->HideObject(Hash("TITLE_SCREEN\\LOOP_GROUP"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_None, OutputRouting_Main);
		SlAudio_Wwise::StopAll(0xFFFFFFFF);
		m_updateStep = kStep_Attract;
		return;
	}
	if (current == kStep_Attract)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
		const float before = m_time;
		const bool fadePending = !triggered_movie;
		m_time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_time;
		if (fadePending && m_time > 0.5f && MoviePlayer2::IsMovieRunning() != 0)
		{
			EmSumoToolNode::SetCurrentFadeState(0xFF000000, 0);
			EmSumoToolNode::FadeScreen(0, 0, 0, 0, 0.5f, eFaderOptions_OverEverything);
			triggered_movie = true;
		}
		if (m_time > 2.0f)
		{
			if (before <= 2.0f && MoviePlayer2::IsMovieRunning() != 0)
			{
				GetSceneManager()->PlayObjectAnimByHash(Hash("TITLE_SCREEN\\START_GROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
				GetSceneManager()->ShowObject(Hash("TITLE_SCREEN\\TEXT_LOOP_GROUP"), true);
				GetSceneManager()->PlayObjectAnimByHash(Hash("TITLE_SCREEN\\TEXT_LOOP_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"),
					PLAYBACK_LINEAR, -1, true);
			}
			bool pressed = false;
			for (unsigned int device = 0; device <SlInput::GetNumInputDevices(); ++device)
			{
				const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(device);
				if ((buttons & cFrontEndManager::Button_Start) != 0 || (buttons & cFrontEndManager::Button_Accept) != 0)
				{
					pressed = true;
					cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
					break;
				}
			}
			if (!pressed && !Network_IsMatchInvite() && MoviePlayer2::IsMovieStopped() == 0)
			{
				return;
			}
			// back to the title screen
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_TitleScreen, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAudio();
			ToolSceneManager()->HideObject(Hash("TITLE_SCREEN\\START_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("TITLE_SCREEN\\TEXT_LOOP_GROUP"), true);
			ToolSceneManager()->ShowObject(Hash("TITLE_SCREEN\\LOOP_GROUP"), true);
			m_time = 0.0f;
			if (pressed)
			{
				EmSumoToolNode::SetCurrentFadeState(0xFF000000, 0);
				EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, eFaderOptions_OverEverything);
			}
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			m_updateStep = kStep_Input;
			return;
		}
	}
	if (current == kStep_MovieEnd)
	{
		m_time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_time;
		if (m_time <= 0.65f)
		{
			return;
		}
		m_time = 0.0f;
		MoviePlayer2::Shutdown();
		m_updateStep = kStep_Input;
		return;
	}
	if (current != kStep_Input)
	{
		if (current == kStep_QuitPopUp)
		{
			if (m_quitAsked == 0)
			{
				m_updateStep = kStep_Input;
			}
			return;
		}
		if (current == kStep_Leave)
		{
			if (PartyManager::IsInitialised() != 0)
			{
				PartyManager::Shutdown();
			}
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_saveWarned = 1;
			m_updateStep = kStep_SaveWarning;
			m_byTap = 1;
			return;
		}
		if (current != kStep_SaveWarning)
		{
			return;
		}
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_saveWarned != 0)
		{
			NextState();
			return;
		}
		GetSceneManager()->HideObject(Hash("TITLE_SCREEN\\LOOP_GROUP"), true);
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINFOSAVEWARNING"), TitleScreen_PopupCallBack, this, -1, 0, 0, -1, 1);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_saveWarned = 1;
		GameManager::m_bPassingTitleScreen = 1;
		m_updateStep = cFrontEndScene::kStep_PopUp;
		return;
	}

	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_updateStep != kStep_Input)
	{
		return;
	}
	int chosen = -1;
	unsigned int invitePads = 0;
	if (!Network_IsMatchInvite())
	{
		for (unsigned int device = 0; device <SlInput::GetNumInputDevices(); ++device)
		{
			const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(device);
			if ((buttons & cFrontEndManager::Button_Start) != 0 || (buttons & cFrontEndManager::Button_Accept) != 0)
			{
				SlGamepadMenu_Platform* const pad = static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[device]);
				chosen = static_cast<int>(device);
				if (pad == 0 || pad->m_lastUsed != SlInputDeviceType_Keyboard || pad->GetType() == SlInputDeviceType_Keyboard)
				{
					break;
				}
			}
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				// back on the PC's menu or virtual pad offers to quit
				SlInputDevice* const input = SlInput::GetInputDevice(device);
				SlDebugPrintfNoLevel(input->GetClassName());
				SlInputDevice* const menu = SlInput::GetInputDevice(device);
				SlInputDevice* const virtualPad = SlInput::GetInputDevice(device);
				if (_stricmp("SlGamepadMenu_Platform", menu->GetClassName()) == 0 ||
					strcmp("SlGamepadVirtual_Platform", virtualPad->GetClassName()) == 0)
				{
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kQUIT_APP"), TitleScene_PopupCallBack, this, static_cast<int>(device), 0, 0, -1, 0);
					m_updateStep = kStep_QuitPopUp;
					break;
				}
			}
		}
	}
	else
	{
		chosen = Network_GetInviteAcceptedPad();
		invitePads = Network_GetAllInvitePads() | 1 << chosen;
	}
	if (SartTestHooks::AutoTitle() && SeTickRate::g_testIslands != SeTickRate::kTestIslands_None)
	{
		// test run: a picture of the islands first, once the screen has faded in
		if (SeTickRate::g_testIslands == SeTickRate::kTestIslands_Wanted && EmSumoToolNode::IsFadeActive() == 0)
		{
			ToolSceneManager()->HideObject(Hash("TITLE_SCREEN\\MAINGROUP"), true);
			ToolSceneManager()->HideObject(Hash("TITLE_SCREEN\\LOOP_GROUP"), true);
			SeTickRate::g_testIslands = SeTickRate::kTestIslands_Shown;
		}
		return;
	}
	if (chosen < 0 && SartTestHooks::AutoTitle() && m_time >= static_cast<float>(SartTestHooks::TitleWait()))
	{
		// test run: the first pad presses start, and there is no save warning
		chosen = 0;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_saveWarned = 1;
	}
	if (chosen == 0)
	{
		if (g_ASNProfile->m_altControlSet == 0)
		{
			g_ASNProfile->m_altControl = UserControlOptions::kAltControl_Pad;
			g_ASNProfile->m_tiltOn = 0;
		}
	}
	else if (chosen < 0)
	{
		// idle: the attract movie after a minute
		m_time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_time;
		if (m_time < 60.0f)
		{
			return;
		}
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 1.0f, eFaderOptions_OverEverything);
		m_updateStep = kStep_AttractStart;
		return;
	}
	SelectInputDevice(static_cast<unsigned int>(chosen));
	cFrontEndManager::SetMasterPlayer(static_cast<unsigned int>(chosen));
	if (PartyManager::IsInitialised() != 0)
	{
		PartyManager::Shutdown();
	}
	PartyManager::Initialise(static_cast<unsigned int>(chosen), invitePads);
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
	MoviePlayer2::StopMovie();
	MoviePlayer2::Shutdown();
	m_updateStep = kStep_SaveWarning;
	m_byTap = 0;
}

// the box tapped: the first pad takes over, the movie stops and the save warning follows
void cTitleScreen::TouchMenu_AreaReleased(unsigned int area)
{
	if (area != 0)
	{
		return;
	}
	if (PartyManager::IsInitialised() != 0)
	{
		PartyManager::Shutdown();
	}
	cFrontEndManager::SetMasterPlayer(0);
	SelectInputDevice(0);
	PartyManager::Initialise(0, 0);
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
	MoviePlayer2::StopMovie();
	MoviePlayer2::Shutdown();
	m_updateStep = kStep_SaveWarning;
}

cTitleScreen::~cTitleScreen()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_listenerOnCamera = 0;
}
