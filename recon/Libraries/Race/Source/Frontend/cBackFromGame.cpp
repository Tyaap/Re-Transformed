// The scene shown when a race returns to the front end: it reloads the front-end resources and
// opens the screen of the mode that was being played.
//
// Members are read raw.
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "cBackFromGame.h"
#include "cCharacterSelectMulti.h"
#include "cFriendsMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLicence.h"
#include "cPartyMenu.h"
#include "cPartyPlayChooseNetType.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "cGrandPrixPodium.h"
#include "cGrandPrixSelect.h"
#include "cLobby.h"
#include "cLobbyVote.h"
#include "cMainMenuScene.h"
#include "cNetwork.h"
#include "cPartyPlayMiniGameModeSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cTitleScreen.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SlCore/Common/SlStringT.h"
#include <stdio.h>
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "cPartyPlayGameModeSelect.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kNumRandomCharacters = 14;

	// Guessed: the names. cBackFromGame's steps, in m_preUpdateStep.
	enum
	{
		kStep_Begin = 0,
		kStep_Loading = 1,
		kStep_Assets = 2,
		kStep_FadeOut = 3,
		kStep_Transition = 4,
		kStep_Save = 5,
		kStep_Saving = 6,
		kStep_LoadClear = 8,
		kStep_ClearLoading = 9,
		kStep_Movie = 10,
		kStep_MoviePlaying = 11,
		kStep_LoadingScreen = 15
	};

	const char* const kLoadingFrontEnd = "ui\\frontend\\Loading_Frontend\\Loading_Frontend";
	const char* const kLicence = "ui\\frontend\\Licence\\Licence";
	const char* const kFruitMachine = "ui\\frontend\\fruitmachine\\fruitmachine";
	const char* const kMainFrontEnd = "ui\\frontend\\NewFE\\MainFE";
	const char* const kStickers = "ui\\frontend\\Stickers\\Stickers";
	const char* const kGameClear = "ui\\frontend\\Game_Clear\\Game_Clear";
}

cBackFromGame::cBackFromGame()
{
	m_toTitle = 0;
	cFriendsMenu::m_bTriggeredFriends = false;
	cLicence::m_bTriggeredLicence = false;
	m_loadingLoaded = 0;
	m_clearShown = 0;
	if (cFrontEndManager::m_bIsDemo == 0)
	{
		::cPartyMenu* const party = new ::cPartyMenu();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyMenu", party, 0x32);
		cPartyMenu::m_Disabled = false;
	}
	const unsigned int value = AudioGameSyncs::GetGameState(AudioState_Frontend);
	SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), value);
}

// takes every racer's mods off
void cBackFromGame::ClearAllMods()
{
	const ::std::vector<RacerInfo* > racers = FeGameDatabaseHelpers::GetAllCharacters(false, false);
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		racers[i]->m_accelerationBonus = 0;
		racers[i]->m_allStarBonus = 0;
		racers[i]->m_boostBonus = 0;
		racers[i]->m_handlingBonus = 0;
		racers[i]->m_speedBonus = 0;
	}
}

// party play: everyone's character is cleared; with the full roster (30 racers) the players
// without one get different random cells (of the first 14), otherwise the "random" cell
void cBackFromGame::SetRandomCharacters()
{
	const ::std::vector<RacerInfo* > racers = FeGameDatabaseHelpers::GetAllCharacters(true, false);
	const unsigned int numRacers = static_cast<unsigned int>(racers.size());
	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	if (mode != eFrontEndMode_Online && mode != eFrontEndMode_PartyPlay)
	{
		return;
	}
	const unsigned int members = PartyManager::CountMemberNum();
	for (unsigned int i = 0; i < members; ++i)
	{
		PartyManager::SetMemberCharacter(PartyManager::GetPadIndexByCount(i), -1);
		if (!cPartyPlayChooseNetType::m_bIsLocal && Network_IsJoinedGame())
		{
			Network_ClearLocalCharacter(PartyManager::GetPadIndexByCount(i));
		}
	}
	if (numRacers == 0x1E)
	{
		int used[16];
		unsigned int numUsed = 0;
		const unsigned int count = PartyManager::CountMemberNum();
		for (unsigned int i = 0; i < count; ++i)
		{
			const int character = PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i));
			if (character != -1)
			{
				used[numUsed++] = character;
			}
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			if (PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i)) != -1)
			{
				continue;
			}
			if (count == 1)
			{
				cCharacterSelectMulti::m_uiSelectedChar[0] = RandGame.genrand_u32() % kNumRandomCharacters;
				continue;
			}
			// a cell nobody has yet
			int cell = static_cast<int>(RandGame.genrand_u32() % kNumRandomCharacters);
			if (numUsed != 0 && cell < 16)
			{
				do
				{
					unsigned int k;
					for (k = 0; k < numUsed; ++k)
					{
						if (cell == used[k])
						{
							break;
						}
					}
					if (k == numUsed)
					{
						break;
					}
					cell = static_cast<int>(RandGame.genrand_u32() % kNumRandomCharacters);
				} while (cell < 16);
			}
			used[numUsed++] = cell;
			cCharacterSelectMulti::m_uiSelectedChar[PartyManager::GetPadIndexByCount(i)] = static_cast<unsigned int>(cell);
		}
	}
	else
	{
		for (unsigned int i = 0; i < members; ++i)
		{
			if (PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(i)) != -1)
			{
				continue;
			}
			if (members != 1)
			{
				cCharacterSelectMulti::m_uiSelectedChar[PartyManager::GetPadIndexByCount(i)] = numRacers;
			}
			else
			{
				cCharacterSelectMulti::m_uiSelectedChar[0] = numRacers;
			}
		}
	}
}

ResourceList g_BackFromGame_Resources;                // 0x00BE2478  only constructed and destroyed

// The way back: the loading screen with its tips while the front end's resources reload, the
// islands, the transition and the auto save; once every star is won the game clear movie plays
// first (once per profile).
void cBackFromGame::PreUpdate()
{
	if (m_preUpdateStep == kStep_Begin)
	{
		g_UsePadSlots = 1;
		PopUpManager::ms_pSE_RTTI_SINGLETON->FlushRequests();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillVoiceScene();
		const unsigned int possible = static_cast<unsigned int>(FeGameDatabaseHelpers::GetMaxStarsPossible());
		if (possible <= static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned()) && g_ASNProfile->m_allStarsSeen == 0)
		{
			// every star won: the game clear movie first
			m_preUpdateStep = kStep_LoadClear;
			EmSumoToolNode::ResetFade();
			g_ASNProfile->m_allStarsSeen = 1;
			return;
		}
		if (m_loadingLoaded == 0)
		{
			g_pResourceManager->LoadResource(SlStringT<char>(kLoadingFrontEnd), ::eResourceType_SumoTool, false);
			m_preUpdateStep = kStep_LoadingScreen;
			return;
		}
		ToolSceneManager()->CreateScene(Hash("LOADING_FRONTEND"), true, 0);
		ToolSceneManager()->ShowScene(Hash("LOADING_ANIM_SCENE"));
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOADING_FRONTEND\\HELP_TIPS_GROUP"), Hash("TIP_SWITCH_START"), Hash("TIP_SWITCH_START"), Hash("TIP_SWITCH_END"), PLAYBACK_LINEAR, -1, true);
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
		// the next five loading tips (TIP_11 .. TIP_46, round and round)
		for (unsigned int i = 0; i < 5; ++i)
		{
			char object[50];
			char tip[10];
			sprintf_s(object, 0x32, "LOADING_FRONTEND\\HELP_TIP_TEXT_%d", i + 1);
			sprintf_s(tip, 10, "TIP_%d", g_ASNProfile->m_nextTip + 1);
			unsigned char* const text = reinterpret_cast<unsigned char*>(ToolSceneManager()->GetTextString(Hash("BUTTON_BAR"), Hash(tip)));
			if (text != 0)
			{
				CSizedStringGen* const generator = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTexts1FC0[i];
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->ReplaceTipText(reinterpret_cast<unsigned char*>(generator->m_pBuffer), text);
				CSizedStringGen* const shown = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTexts1FC0[i];
				ToolSceneManager()->ChangeTextObjectString(Hash(object), shown);
			}
			g_ASNProfile->m_nextTip += 1;
			if (g_ASNProfile->m_nextTip > ::cASNProfile::kLastTip)
			{
				g_ASNProfile->m_nextTip = ::cASNProfile::kFirstTip;
			}
		}
		ClearAllMods();
		::cFrontEndManager::StartLoadingFESoundBank();
		g_pResourceManager->LoadResource(SlStringT<char>(kLicence), ::eResourceType_SumoTool, false);
		g_pResourceManager->LoadResource(SlStringT<char>(kFruitMachine), ::eResourceType_SumoTool, true);
		g_pResourceManager->LoadResource(SlStringT<char>(kMainFrontEnd), ::eResourceType_SumoTool, false);
		g_pResourceManager->LoadResource(SlStringT<char>(kStickers), ::eResourceType_SumoTool, false);
		m_preUpdateStep = kStep_Loading;
	}
	if (m_preUpdateStep == kStep_Loading)
	{
		const bool loading = g_pResourceManager->IsLoading(SlStringT<char>(kStickers)) == 1 || g_pResourceManager->IsLoading(SlStringT<char>(kMainFrontEnd)) == 1 || g_pResourceManager->IsLoading(SlStringT<char>(kLicence)) == 1 || g_pResourceManager->IsLoading(SlStringT<char>(kFruitMachine)) == 1;
		if (loading || ::cFrontEndManager::IsLoadingFESoundBank() != 0)
		{
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->LoadFrontendAssets(0);
		m_preUpdateStep = kStep_Assets;
	}
	if (m_preUpdateStep == kStep_Assets)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AreFrontendAssetsLoading())
		{
			return;
		}
		m_fadeTime = 0.0f;
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 1.0f, ::eFaderOptions_OverEverything);
		m_preUpdateStep = kStep_FadeOut;
	}
	if (m_preUpdateStep == kStep_FadeOut)
	{
		m_fadeTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		if (m_fadeTime >= 1.0f && EmSumoToolNode::IsFadeActive() == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableDOF();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetLights(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
			ToolSceneManager()->KillScene(Hash("LOADING_FRONTEND"));
			g_pResourceManager->UnloadResource(SlStringT<char>(kLoadingFrontEnd));
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
			m_preUpdateStep = kStep_Transition;
		}
	}
	if (m_preUpdateStep == kStep_Transition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
		if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")) == 0)
		{
			ToolSceneManager()->CreateScene(Hash("GRADS"), true, 0);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		if (ToolSceneManager()->IsSceneCreated(Hash("SMALLLOADING")) != 0)
		{
			ToolSceneManager()->HideScene(Hash("SMALLLOADING"));
		}
		if (ToolSceneManager()->IsSceneCreated(Hash("LOADING_ANIM_SCENE")) != 0)
		{
			ToolSceneManager()->HideScene(Hash("LOADING_ANIM_SCENE"));
		}
		m_preUpdateStep = kStep_Save;
	}
	if (m_preUpdateStep == kStep_Save)
	{
		if (GameManager::m_bSoftResetToTitle != 0)
		{
			GameManager::m_bSoftResetToTitle = 0;
			m_toTitle = 1;
			NextState();
			return;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->m_openCounter = 0;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddListener();
		SoftResetManager::ms_pSE_RTTI_SINGLETON->EnablePolling();
		g_ASNProfile->OnSave();
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		m_preUpdateStep = kStep_Saving;
	}
	if (m_preUpdateStep == kStep_Saving && SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
	{
		NextState();
	}
	if (m_preUpdateStep == kStep_LoadClear)
	{
		g_pResourceManager->LoadResource(SlStringT<char>(kGameClear), ::eResourceType_SumoTool, false);
		m_preUpdateStep = kStep_ClearLoading;
	}
	if (m_preUpdateStep == kStep_ClearLoading)
	{
		if (g_pResourceManager->IsLoading(SlStringT<char>(kGameClear)) == 1)
		{
			return;
		}
		m_preUpdateStep = kStep_Movie;
	}
	if (m_preUpdateStep == kStep_Movie)
	{
		MoviePlayer2::Initialise(true);
		MoviePlayer2::PlayMovie("gameclear", false);
		m_movieTime = 0.0f;
		m_preUpdateStep = kStep_MoviePlaying;
	}
	if (m_preUpdateStep == kStep_MoviePlaying)
	{
		if (!MoviePlayer2::IsMovieStopped())
		{
			MoviePlayer2::Update();
			m_movieTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
			if (m_movieTime > 9.0f && m_clearShown == 0)
			{
				const unsigned int scene = Hash("GAME_CLEAR");
				if (::GetSceneManager()->IsSceneCreated(scene) == 0)
				{
					::GetSceneManager()->CreateScene(Hash("GAME_CLEAR"), true, 0);
				}
				::GetSceneManager()->PlayObjectAnimByHash(Hash("GAME_CLEAR\\GAME_CLEAR_GROUP"), Hash("ANIM_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
				m_clearShown = 1;
			}
		}
		else
		{
			EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 0.01f, ::eFaderOptions_OverEverything);
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			m_preUpdateStep = kStep_Begin;
			ToolSceneManager()->KillScene(Hash("GAME_CLEAR"));
			g_pResourceManager->UnloadResource(SlStringT<char>(kGameClear));
		}
	}
	if (m_preUpdateStep == kStep_LoadingScreen && g_pResourceManager->IsLoading(SlStringT<char>(kLoadingFrontEnd)) != 1)
	{
		m_loadingLoaded = 1;
		m_preUpdateStep = kStep_Begin;
	}
}

// the screen of the mode that was played (the grand prix podium after the last round, the lobby
// or its vote online), or the title screen
void cBackFromGame::Finish()
{
	SetRandomCharacters();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetInFrontEnd(true);
	const char* name;
	::cFrontEndScene* scene;
	if (m_toTitle != 0)
	{
		Network_Reset(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_TitleScreen, OutputRouting_Main);
		scene = new ::cTitleScreen();
		name = "cTitleScreen";
	}
	else
	{
		switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
		{
		case ::eFrontEndMode_SingleRace:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
			scene = new (kMemAlloc) ::cSingleRaceTrackSelect();
			name = "cSingleRaceTrackSelect";
			break;
		case ::eFrontEndMode_WorldTour:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_WorldTour, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourSelectEvent", new (kMemAlloc) ::cWorldTourSelectEvent(), 3);
			cWorldTourSelectEvent::m_bResetAssets = true;
			return;
		case ::eFrontEndMode_GrandPrix:
			if (GrandPrixTournament::m_CurrentRound < 4)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
				scene = new (kMemAlloc) ::cGrandPrixSelect();
				name = "cGrandPrixSelect";
			}
			else
			{
				scene = new (kMemAlloc) ::cGrandPrixPodium();
				name = "cGrandPrixPodium";
			}
			break;
		case ::eFrontEndMode_TimeAttack:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
			scene = new (kMemAlloc) ::cTimeAttackSelect();
			name = "cTimeAttackSelect";
			break;
		case ::eFrontEndMode_Online:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_GP_Battle_Online, OutputRouting_Main);
			if (!Network_IsNetworkGame() || Network_IsError())
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new (kMemAlloc) ::cMainMenuScene(), 3);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
				return;
			}
			if (!Network_IsReturningToLobby() && Network_GetNumPlayingPeers() > 1)
			{
				scene = new (kMemAlloc) ::cLobbyVote();
				name = "cLobbyVote";
			}
			else
			{
				scene = new (kMemAlloc) ::cLobby();
				name = "cLobby";
			}
			break;
		case ::eFrontEndMode_PartyPlay:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
			if (Network_IsNetworkGame() && Network_IsError())
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new (kMemAlloc) ::cMainMenuScene(), 3);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
				return;
			}
			if (!cPartyPlayGameModeSelect::m_bModeIsMinigame)
			{
				scene = new (kMemAlloc) ::cLobby();
				name = "cLobby";
			}
			else
			{
				scene = new (kMemAlloc) ::cPartyPlayMiniGameModeSelect();
				name = "cPartyPlayMiniGameModeSelect";
			}
			break;
		default:
			return;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene(name, scene, 3);
}

cBackFromGame::~cBackFromGame()
{
}
