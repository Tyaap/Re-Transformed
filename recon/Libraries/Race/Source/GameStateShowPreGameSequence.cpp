// The track introduction before a race: once the track intro and result resources are in, the loading screen
// goes, the "INLINE3_TRACK_INTRO" scene shows the track's logo over the scenic intro cameras and waits for
// confirm (or, online, two seconds); in mirror mode the picture flips back and forth a few times first. Then
// the countdown state (5) follows.
// The state's members are read raw (three bases): the ITouchMenu base, the IMouseMenu base, a StateTimer
// (duration, elapsed, limit), "intro scene created", "loading screen killed", "intro scenes killed", "skip",
// "confirm sound played", a second StateTimer for the mirror flips, the flips left, "start the mirror intro",
// "end the mirror intro", "re-enable soft reset polling", and the state's ResourceList. The k* names are
// descriptive guesses; the render node accessor has no name.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameConfig.h"
#include "GameDataLoader.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"

#include "ResourceList.h"
#include "ResourceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SecondaryScreenManager.h"
#include "SlInput/Common/SlInput.h"
#include "SoftResetManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "TrackManager.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include <stdio.h>
#include <string.h>
#include "ToolSceneManager.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/GamePause.h"
#include "SeCore/Common/SeMessageManagerTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kRenderFlag_Mirrored = 0x400000;

	const int kMirrorFlips = 5;
	const float kIntroTime = 30.0f;
	const float kOnlineIntroTime = 2.0f;
	const float kLeaveDelay = 0.1f;
	const float kMirrorStartTime = 0.6666667f;
	const float kMirrorFlipTime = 0.21666667f;
	const float kMirrorEndTime = 2.0f;
}

void GameState_ShowPreGameSequence::ShowTrackLogo() const
{
	const unsigned int logo = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_trackIntroLogo;
	char name[64];
	sprintf_s(name, sizeof(name), "INTRO_%s", RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_pTrackIntroIP);
	for (unsigned int i = 0; i < strlen(name); ++i)
	{
		if (name[i] >= 'a' && name[i] <= 'z')
		{
			name[i] ^= 0x20;
		}
	}
	if (m_sceneCreated == 0)
	{
		return;
	}
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash(name), true, 0))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetNewTexture(Hash("INLINE3_TRACK_INTRO\\TRACK_LOGO"), logo, Hash(name));
	}
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_TrackCharacterTitleOn, OutputRouting_Main);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("INLINE3_TRACK_INTRO\\TRACK_LOGO"), Hash("AMIN_ON_START"), Hash("ANIM_ON_END"),
		PLAYBACK_LINEAR, true);
}

void GameState_ShowPreGameSequence::CreateTrackIntroScene()
{
	if (m_sceneCreated != 0)
	{
		return;
	}
	m_sceneCreated = 0;
	if (!ToolSceneManager()->IsSceneCreated(Hash("ONLINELOADING")))
	{
		m_sceneCreated = static_cast<char>(ToolSceneManager()->CreateScene(Hash("INLINE3_TRACK_INTRO"), true, 0));
		if (m_sceneCreated == 1)
		{
			if (!Network_IsNetworkGame())
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash("INLINE3_TRACK_INTRO\\BUTTONS"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"),
					PLAYBACK_LINEAR, true);
			}
			if (g_GameConfig.m_mirrored != 0)
			{
				m_startMirror = 1;
				m_mirrorTimer.m_fLimit = 1.0f;
				m_mirrorTimer.m_fDuration = 1.0f;
				m_mirrorTimer.m_fElapsed = 0.0f;
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
				->RemapTextObjButtons(Hash("INLINE3_TRACK_INTRO\\TEXT_BUTTON_1"), 0, 0, 0, false);
			ShowTrackLogo();
		}
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
}

void GameState_ShowPreGameSequence::TouchMenu_AreaReleased(unsigned int)
{
	m_skip = 1;
}

void GameState_ShowPreGameSequence::OnLoadResources()
{
	ResourceList& icons = GameDataLoader::s_CharacterIconResources;
	if (!icons.IsLoaded())
	{
		// the finish screen and every viewed racer's result pictures
		icons.ClearResourceList();
		icons.AddResource(SlStringT<char>("ui\\frontend\\finishGP\\finishGP"), ::eResourceType_SumoTool, false);
		for (int i = RaceHandler::m_iNumActiveRacers - 1; i >= 0; --i)
		{
			if (RaceHandler::m_ppCar == 0 || i >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			const Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer == 0 || racer->m_view == Racer::kNoView || racer->m_pRacerInfo == 0)
			{
				continue;
			}
			char resource[64];
			sprintf_s(resource, sizeof(resource), "ui\\frontend\\raceresults\\raceresults%s",
				racer->m_pRacerInfo->m_pName);
			icons.AddResource(SlStringT<char>(resource), ::eResourceType_SumoTool, false);
		}
		icons.StartLoadResources();
	}
	char trackIntro[128];
	sprintf_s(trackIntro, sizeof(trackIntro), "ui\\frontend\\track_intro\\track_intro_%s",
		RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_pTrackIntroIP);
	ResourceList& resources = m_resources;
	resources.ClearResourceList();
	resources.AddResource(SlStringT<char>("ui\\frontend\\track_intro\\track_intro"), ::eResourceType_SumoTool, false);
	resources.AddResource(SlStringT<char>(trackIntro), ::eResourceType_SumoTool, false);
	resources.StartLoadResources();
}

void GameState_ShowPreGameSequence::KillLoadingScreen()
{
	Hash("ONLINELOADING");
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("LOADING_ANIM_SCENE")) &&
		(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour || cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_TimeAttack))
	{
		// the world tour loading screen
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("WORLD_TOUR_LOADING"));
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(Hash("LOADING_ANIM_SCENE"));
		g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\Loading_WorldTour\\Loading_WorldTour"));
		char resource[100];
		sprintf_s(resource, sizeof(resource), "ui\\frontend\\Loading_WorldTour\\%s", g_GameConfig.m_pTrack->m_pLoadingScreen);
		g_pResourceManager->UnloadResource(SlStringT<char>(resource));
	}
	else if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("FRUIT_MACHINE")))
	{
		// the grand prix loading screen
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("FRUIT_MACHINE"));
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("FRUIT_MACHINE_LOADING_ICON"));
		g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"));
		char resource[100];
		sprintf_s(resource, sizeof(resource), "ui\\frontend\\Loading_WorldTour\\%s", g_GameConfig.m_pTrack->m_pLoadingScreen);
		g_pResourceManager->UnloadResource(SlStringT<char>(resource));
	}
	else if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("SMALLLOADING")))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(Hash("SMALLLOADING"));
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(Hash("LOADING_ANIM_SCENE"));
	}
	m_loadingKilled = true;
	RaceHandler::Enable3DRendering();
}

void GameState_ShowPreGameSequence::OnSynchronisedUpdate()
{
	if (m_resources.IsLoaded() && GameDataLoader::s_CharacterIconResources.IsLoaded() &&
		!m_loadingKilled)
	{
		KillLoadingScreen();
		CreateTrackIntroScene();
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 0.2f, ::eFaderOptions_OverEverything);
	}
}

void GameState_ShowPreGameSequence::OnEnter()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_None, OutputRouting_Main);
	RaceHandler::m_pWorld->m_pAudioManager->SetMusicState(AudioState_Intro);
	RaceHandler::m_pWorld->m_pAudioManager->StopMusic();
	RaceHandler::m_pWorld->m_pAudioManager->PlayMusic();
	RaceHandler::m_pWorld->m_pAudioManager->RestartAudio(1);
	SoftResetManager::ms_pSE_RTTI_SINGLETON->DisablePolling();
	m_sceneCreated = 0;
	m_loadingKilled = false;
	m_introKilled = false;
	m_skip = 0;
	m_confirmPlayed = false;
	m_restorePolling = 1;
	RaceHandler::m_pTrack->Enable();
	RaceHandler::m_eRaceSituation = ::eRaceSituation_PreGame;
	RaceHandler::SetFullScreen(false);
	RaceHandler::SetAllRacersAlternateState(1);
	RaceHandler::UpdateRacerInfos();
	RaceHandler::UpdateCurrentPositions();
	RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_PreRace_Intro);
	OnLoadResources();
	if (!RaceHandler::StartScenicCameras("TrackIntroCameras", ::eCameraGroupType_Loop, 0))
	{
		RaceHandler::SetFullScreen(true);
	}
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SendAudioEventMessage(SeMessageKind_GameEvent, 0x28);
	}
	m_sceneCreated = 0;
	const float introTime = Network_IsNetworkGame() ? kOnlineIntroTime : kIntroTime;
	m_timer.m_fLimit = introTime;
	m_timer.m_fDuration = introTime;
	m_timer.m_fElapsed = 0.0f;
	m_mirrorTimer.m_fElapsed = 0.0f;
	m_flipsLeft = 0;
	m_endMirror = 0;
	m_startMirror = 0;
	if (g_GameConfig.m_mirrored != 0)
	{
		SePtr<SeWindowNode > node(SeWindowManager::GetDefaultWindow().Get());
		if (node != 0)
		{
			node.Get()->m_flags &= ~kRenderFlag_Mirrored;
		}
	}
	if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed())
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(1);
	}
	else
	{
		SlInput::SetFocusChannel(1);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	g_UsePadSlots = 1;
}

void GameState_ShowPreGameSequence::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	if (!m_loadingKilled)
	{
		KillLoadingScreen();
		EmSumoToolNode::ResetFade();
	}
	m_resources.UnloadResources();
	if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed())
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(0);
	}
	else
	{
		SlInput::SetFocusChannel(0);
	}
	if (g_GameConfig.m_mirrored != 0)
	{
		SePtr<SeWindowNode > node(SeWindowManager::GetDefaultWindow().Get());
		if (node != 0)
		{
			node.Get()->m_flags |= kRenderFlag_Mirrored;
		}
	}
}

void GameState_ShowPreGameSequence::FlipTrack()
{
	SePtr<SeWindowNode > node(SeWindowManager::GetDefaultWindow().Get());
	if (node != 0)
	{
		// the mirrored bit (22) inverted as a one-bit field: the new bit merged into the flags
		const unsigned int flags = node.Get()->m_flags;
		node.Get()->m_flags = flags ^ (((~(flags >> 22) & 1) << 22 ^ flags) & kRenderFlag_Mirrored);
	}
}

void GameState_ShowPreGameSequence::OnUpdate()
{
	if (!m_resources.IsLoaded() || !GameDataLoader::s_CharacterIconResources.IsLoaded() ||
		g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\track_intro\\track_intro")) ||
		g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\finishGP\\finishGP")))
	{
		return;
	}
	if (m_restorePolling != 0)
	{
		SoftResetManager::ms_pSE_RTTI_SINGLETON->EnablePolling();
		m_restorePolling = 0;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(SlInput::ms_uCurrentFocusChannel, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Update();
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = m_timer.m_fElapsed + dt;
	if (m_sceneCreated == 0)
	{
		m_sceneCreated = static_cast<char>(ToolSceneManager()->CreateScene(Hash("INLINE3_TRACK_INTRO"), true, 0));
		if (m_sceneCreated == 1)
		{
			if (!Network_IsNetworkGame())
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash("INLINE3_TRACK_INTRO\\BUTTONS"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"),
					PLAYBACK_LINEAR, true);
			}
			if (g_GameConfig.m_mirrored != 0)
			{
				m_startMirror = 1;
				m_mirrorTimer.m_fLimit = 1.0f;
				m_mirrorTimer.m_fDuration = 1.0f;
				m_mirrorTimer.m_fElapsed = 0.0f;
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
				->RemapTextObjButtons(Hash("INLINE3_TRACK_INTRO\\TEXT_BUTTON_1"), 0, 0, 0, false);
			ShowTrackLogo();
		}
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	}
	if (m_skip == 0)
	{
		if (!Network_IsNetworkGame())
		{
			if (m_timer.m_fElapsed > 1.0f &&
				(cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice) & ::cFrontEndManager::Button_Accept) != 0)
			{
				m_skip = 1;
			}
		}
		else if (m_timer.m_fLimit <= m_timer.m_fElapsed)
		{
			m_skip = 1;
		}
	}
	if (m_skip == 1)
	{
		if (!m_confirmPlayed)
		{
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
			m_confirmPlayed = true;
		}
		if (!m_introKilled)
		{
			char name[64];
			sprintf_s(name, sizeof(name), "INTRO_%s", RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_pTrackIntroIP);
			for (unsigned int i = 0; i < strlen(name); ++i)
			{
				if (name[i] >= 'a' && name[i] <= 'z')
				{
					name[i] ^= 0x20;
				}
			}
			if (ToolSceneManager()->IsSceneCreated(Hash("INLINE3_TRACK_INTRO")))
			{
				ToolSceneManager()->KillScene(Hash("INLINE3_TRACK_INTRO"));
			}
			if (ToolSceneManager()->IsSceneCreated(Hash(name)))
			{
				ToolSceneManager()->KillScene(Hash(name));
			}
			m_introKilled = true;
			m_timer.m_fLimit = kLeaveDelay;
			m_timer.m_fDuration = kLeaveDelay;
			m_timer.m_fElapsed = 0.0f;
		}
		else if (m_timer.m_fLimit <= m_timer.m_fElapsed)
		{
			Goto(StateID_SyncNetwork);
		}
	}

	// the mirror intro: the picture flips a few times
	if (m_flipsLeft < 1 && m_endMirror == 0 && m_startMirror == 0)
	{
		return;
	}
	m_mirrorTimer.m_fElapsed = dt + m_mirrorTimer.m_fElapsed;
	if (!(m_mirrorTimer.m_fLimit <= m_mirrorTimer.m_fElapsed))
	{
		return;
	}
	float next;
	if (m_startMirror != 0)
	{
		m_startMirror = 0;
		m_flipsLeft = kMirrorFlips;
		ToolSceneManager()->PlayObjectAnimByHash(Hash("INLINE3_TRACK_INTRO\\MIRROR_INTRO_GROUP"), Hash("ANIM_ON_START"),
			Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
		next = kMirrorStartTime;
	}
	else
	{
		if (m_endMirror != 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("INLINE3_TRACK_INTRO\\MIRROR_INTRO_GROUP"), Hash("ANIM_OFF_START"),
				Hash("ANIM_OFF_END"), PLAYBACK_LINEAR, true);
			m_endMirror = 0;
			return;
		}
		if (m_flipsLeft < 1)
		{
			return;
		}
		--m_flipsLeft;
		FlipTrack();
		if (m_flipsLeft == 0)
		{
			next = kMirrorEndTime;
			m_endMirror = 1;
		}
		else
		{
			next = kMirrorFlipTime;
		}
	}
	m_mirrorTimer.m_fLimit = next;
	m_mirrorTimer.m_fDuration = next;
	m_mirrorTimer.m_fElapsed = 0.0f;
}
