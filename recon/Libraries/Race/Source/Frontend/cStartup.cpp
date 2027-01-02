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
#include "Libraries/Race/Source/SartTestHooks.h"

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
	const float g_BlendOutTime = 0.25f;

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

ResourceList g_FrontendToolResources;  // 0x00BE2528


cStartup::cStartup()
{
	m_timer = 0.0f;
	m_listening = false;
	m_skip = false;
}

// listens for any button (two whole-screen areas: id 0 and id 0x20). Not in the original: from the scene's first update, not
// only once the logos play, and the mouse too, which the front end else takes up when the resident data has loaded
void cStartup::Listen()
{
	cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	if (m_listening)
	{
		return;
	}
	m_listening = true;
	frontEnd->m_pTouchAreaList->Clear();
	frontEnd->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	frontEnd->m_pTouchAreaList->AddArea(kFullScreenArea, cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button,
		TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	if (frontEnd->m_pMouseHelper->m_pMouse == 0)
	{
		frontEnd->m_pMouseHelper->SetDefaultMouse();
	}
	frontEnd->m_pMouseHelper->m_pListener = this;
	frontEnd->m_pMouseHelper->Start();
	frontEnd->m_pTouchHelperPtr->m_pListener = this;
	frontEnd->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	frontEnd->m_pTouchHelperPtr->Start();
}

// Not in the original (which looked only in the attract movie, and after five seconds of it): a press skips the part shown. A button's state is set in the
// one update it goes down in, so the press doesn't count again on the title screen.
void cStartup::LookForPress()
{
	for (unsigned int pad = 0; pad < SlInput::GetNumInputDevices(); ++pad)
	{
		const unsigned int state = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(pad);
		m_skip = m_skip || (state & (cFrontEndManager::Button_Start | cFrontEndManager::Button_Accept)) != 0;
	}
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

// waits for the pre-load, the sound bank and the licence splash, then starts the logo movie
void cStartup::PreUpdate()
{
	Listen();
	LookForPress();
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
		NextState();
	}
}

// Update (the movie runs every frame, the timer counts real time):
//   0  when the logo movie stops, shut it down;
//   1  make and show the licence splash, start the resident data load when it is not loaded,
//      queue the front-end packages (main front end, stickers, licence, fruit machine; the last
//      one asks for the list to be sorted) with the 3D manager's assets and start loading;
//   2  until both have loaded show the loading animation after five seconds; once loaded (and
//      at least five seconds in, or with a press, not in the original) fade out;
//   3  after the fade drop the loading animation and the splash, play the "drifting" movie and
//      the front-end music;
//   4  once the movie has run 0.2 s fade back in (from black);
//   5  after the fade, any pad's start / accept (the original's: after five seconds), the movie's end or a
//      match invite moves on: straight away when the movie has ended, else after a fade (6).
// Not in the original: a press ends one part: the logos (0), the licence splash (1 and 2, once both have loaded) or the attract
// movie (4 and 5; during the fade before it, 3, it is left out).
bool cStartup::ms_skipIntro = false;

namespace
{
	bool cStartup_SkipIntro()
	{
		return cStartup::ms_skipIntro || SartTestHooks::SkipIntro();
	}
}

bool cStartup::Skipping() const
{
	return m_skip || cStartup_SkipIntro();
}

void cStartup::Update()
{
	MoviePlayer2::Update();
	LookForPress();
	const float before = m_timer;
	float now = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_timer;
	m_timer = now;
	switch (m_updateStep)
	{
	case kStep_LogoMovie:
		if (MoviePlayer2::IsMovieStopped() || Skipping())
		{
			MoviePlayer2::StopMovie();
			MoviePlayer2::Shutdown();
			m_skip = false;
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
		g_FrontendToolResources.ClearResourceList();
		g_FrontendToolResources.AddResource(SlStringT<char>("ui\\frontend\\NewFE\\MainFE"), ::eResourceType_SumoTool, false);
		g_FrontendToolResources.AddResource(SlStringT<char>("ui\\frontend\\Stickers\\Stickers"), ::eResourceType_SumoTool, false);
		g_FrontendToolResources.AddResource(SlStringT<char>("ui\\frontend\\Licence\\Licence"), ::eResourceType_SumoTool, false);
		g_FrontendToolResources.AddResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"), ::eResourceType_SumoTool, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->LoadFrontendAssets(&g_FrontendToolResources);
		g_FrontendToolResources.SortList();
		g_FrontendToolResources.StartLoadResources();
		m_timer = 0.0f;
		m_updateStep = kStep_Loading;
		// fall through
	case kStep_Loading:
		if (GameManager::ms_pSE_RTTI_SINGLETON->IsResidentDataLoaded() && g_FrontendToolResources.IsLoaded())
		{
			if (kMinimumLoadTime < m_timer || Skipping())
			{
				SlDebugPrintfNoLevel("Resident Load Complete after %.2fs", static_cast<double>(m_timer));
				EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, g_BlendOutTime, eFaderOptions_OverEverything);
				m_timer = 0.0f;
				m_skip = false;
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
			if (Skipping())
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
			EmSumoToolNode::FadeScreen(0, 0, 0, 0, g_BlendOutTime, eFaderOptions_OverEverything);
			m_updateStep = kStep_Attract;
		}
		break;
	case kStep_Attract:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
			LookForPress();
			for (unsigned int pad = 0; pad <SlInput::GetNumInputDevices(); ++pad)
			{
				if (MoviePlayer2::IsMovieStopped() || Network_IsMatchInvite() || m_skip)
				{
					m_timer = 0.0f;
					if (!MoviePlayer2::IsMovieStopped())
					{
						EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, g_BlendOutTime, eFaderOptions_OverEverything);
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
