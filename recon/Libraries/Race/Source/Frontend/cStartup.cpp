#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cMouseMenuHelper.h"
#include "cStartup.h"
#include "cTitleScreen.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlInput/Common/SlInput.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <windows.h>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the front end sound bank and licence splash loading started
	// (after the pre-load), waiting for them, the logo movie and touch areas started.
	enum
	{
		kPreStep_Load = 0,
		kPreStep_Loading = 1,
		kPreStep_Start = 2
	};

	const char* const kLicenceSplash = "ui\\frontend\\LicenceSplash\\LicenceSplash";

	const float kMinimumLoadTime = 5.0f;
	const float kFadeTime = 0.25f;

	// Guessed: the names. The boot sequence, in m_updateStep: the logo movie, the resident and front end
	// loads under the licence splash, a fade, the attract movie and its fade out.
	enum
	{
		kStep_LogoMovie = 0,
		kStep_StartLoad = 1,
		kStep_Loading = 2,
		kStep_LoadFade = 3,
		kStep_AttractStart = 4,
		kStep_Attract = 5,
		kStep_AttractFade = 6,
		kStep_Done = 7
	};
}

ResourceList g_StartupResources;  // 0x00BE2528

namespace
{
	// Not in the original game: with SART_SKIPINTRO set (automated test runs, tests\run_game_tests.ps1) the logo
	// movie is stopped at once, the load has no minimum time and the attract movie is not played.
	bool cStartup_SkipIntro()
	{
		static int s_skip = -1;
		if (s_skip < 0)
		{
			char text[8];
			const DWORD length = GetEnvironmentVariableA("SART_SKIPINTRO", text, sizeof(text));
			s_skip = length != 0 && length < sizeof(text) && text[0] != '0' ? 1 : 0;
		}
		return s_skip != 0;
	}
}

cStartup::cStartup()
{
	m_timer = 0.0f;
}

void cStartup::PostUpdate()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	NextState();
}

void cStartup::Finish()
{
	cTitleScreen* const title = new cTitleScreen();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cTitleScreen", title, 3);
}

// waits for the pre-load, the sound bank and the licence splash, then starts the logo movie and
// listens for any button (two whole-screen areas: id 0 and id 0x20)
void cStartup::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Load && GameManager::ms_pSE_RTTI_SINGLETON->IsPreLoadComplete())
	{
		cFrontEndManager::StartLoadingFESoundBank();
		g_pResourceManager->LoadResource(SlStringT<char>(kLicenceSplash), eResourceType_SumoTool, false);
		m_preUpdateStep = kPreStep_Loading;
	}
	if (m_preUpdateStep == kPreStep_Loading)
	{
		if (cFrontEndManager::IsLoadingFESoundBank() != 0)
		{
			return;
		}
		if (g_pResourceManager->IsLoading(SlStringT<char>(kLicenceSplash)) != 0)
		{
			return;
		}
		m_preUpdateStep = kPreStep_Start;
	}
	if (m_preUpdateStep == kPreStep_Start)
	{
		g_UsePadSlots = 1;
		MoviePlayer2::Initialise(true);
		MoviePlayer2::PlayMovie("logos", false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_None, OutputRouting_Main);
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager != 0)
		{
			c3dManager::StopAllAudio();
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, cFrontEndManager::Button_Accept,
			::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		NextState();
	}
}

// Update (the movie runs every frame, the timer counts real time):
//   0  when the logo movie stops, shut it down;
//   1  make and show the licence splash, start the resident data load when it is not loaded,
//      queue the front-end packages (main front end, stickers, licence, fruit machine; the last
//      one asks for the list to be sorted) with the 3D manager's assets and start loading;
//   2  until both have loaded show the loading animation after five seconds; once loaded (and
//      at least five seconds in) fade out;
//   3  after the fade drop the loading animation and the splash, play the "drifting" movie and
//      the front-end music;
//   4  once the movie has run 0.2 s fade back in (from black);
//   5  after the fade, any pad's start / accept (after five seconds), the movie's end or a
//      match invite moves on: straight away when the movie has ended, else after a fade (6).
void cStartup::Update()
{
	MoviePlayer2::Update();
	const float before = m_timer;
	float now = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_timer;
	m_timer = now;
	switch (m_updateStep)
	{
	case kStep_LogoMovie:
		if (MoviePlayer2::IsMovieStopped() || cStartup_SkipIntro())
		{
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			m_updateStep = kStep_StartLoad;
		}
		break;
	case kStep_StartLoad:
		if (!ToolSceneManager()->IsSceneCreated(Hash("LICENCESPLASH")))
		{
			GetSceneManager()->CreateScene(Hash("LICENCESPLASH"), true, 0);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LICENCESPLASH\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		if (!GameManager::ms_pSE_RTTI_SINGLETON->IsResidentDataLoaded())
		{
			GameManager::ms_pSE_RTTI_SINGLETON->StartLoadResidentData();
		}
		g_StartupResources.ClearResourceList();
		g_StartupResources.AddResource(SlStringT<char>("ui\\frontend\\NewFE\\MainFE"), ::eResourceType_SumoTool, false);
		g_StartupResources.AddResource(SlStringT<char>("ui\\frontend\\Stickers\\Stickers"), ::eResourceType_SumoTool, false);
		g_StartupResources.AddResource(SlStringT<char>("ui\\frontend\\Licence\\Licence"), ::eResourceType_SumoTool, false);
		g_StartupResources.AddResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"), ::eResourceType_SumoTool, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->LoadFrontendAssets(&g_StartupResources);
		g_StartupResources.Sort();
		g_StartupResources.StartLoadResources();
		m_timer = 0.0f;
		m_updateStep = kStep_Loading;
		// fall through
	case kStep_Loading:
		if (GameManager::ms_pSE_RTTI_SINGLETON->IsResidentDataLoaded() && g_StartupResources.IsLoaded())
		{
			if (kMinimumLoadTime < m_timer || cStartup_SkipIntro())
			{
				SlDebugPrintfNoLevel("Resident Load Complete after %.2fs", static_cast<double>(m_timer));
				EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, kFadeTime, eFaderOptions_OverEverything);
				m_timer = 0.0f;
				m_updateStep = kStep_LoadFade;
			}
		}
		else if (before < kMinimumLoadTime && !(m_timer <= kMinimumLoadTime))
		{
			ToolSceneManager()->ShowScene(Hash("LOADING_ANIM_SCENE"));
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), Hash("LOOP_START"),
				Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
		}
		break;
	case kStep_LoadFade:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			GetSceneManager()->HideScene(Hash("LOADING_ANIM_SCENE"));
			GetSceneManager()->KillScene(Hash("LICENCESPLASH"));
			if (cStartup_SkipIntro())
			{
				// as when the attract movie ends: on to the title screen
				m_timer = 0.0f;
				NextState();
				m_updateStep = kStep_Done;
				break;
			}
			MoviePlayer2::Initialise(true);
			MoviePlayer2::PlayMovie("drifting", false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_None, OutputRouting_Main);
			SlAudio_Wwise::StopAll(0xFFFFFFFF);
			m_timer = 0.0f;
			m_updateStep = kStep_AttractStart;
		}
		break;
	case kStep_AttractStart:
		if (!MoviePlayer2::ms_bRunning)
		{
			m_timer = 0.0f;
		}
		else if (0.2f < now)
		{
			EmSumoToolNode::SetCurrentFadeState(0xFF000000, 0);
			EmSumoToolNode::FadeScreen(0, 0, 0, 0, kFadeTime, eFaderOptions_OverEverything);
			m_updateStep = kStep_Attract;
		}
		break;
	case kStep_Attract:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
			for (unsigned int pad = 0; pad <SlInput::GetNumInputDevices(); ++pad)
			{
				const unsigned int state = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(pad);
				if (MoviePlayer2::IsMovieStopped() || Network_IsMatchInvite()
					|| (((state & cFrontEndManager::Button_Start) != 0 || (state & cFrontEndManager::Button_Accept) != 0) && kMinimumLoadTime < m_timer))
				{
					m_timer = 0.0f;
					if (!MoviePlayer2::IsMovieStopped())
					{
						EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, kFadeTime, eFaderOptions_OverEverything);
						m_updateStep = kStep_AttractFade;
					}
					else
					{
						MoviePlayer2::StopMovie();
						MoviePlayer2::Shutdown();
						NextState();
						m_updateStep = kStep_Done;
					}
					break;
				}
			}
		}
		break;
	case kStep_AttractFade:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			NextState();
		}
		break;
	}
}

cStartup::~cStartup()
{
}
