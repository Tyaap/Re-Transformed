#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cMouseMenuHelper.h"
#include "cOptions.h"
#include "cOptionsCredits.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cWorldTourChapterSelect.h"
#include "cWorldTourSelectEvent.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include <new>
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

bool cOptionsCredits::m_bPlaying;                                           // 0x00C562D8

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the screen faded out, waiting for the fade (then the credits scene started), the credits rolling.
	enum
	{
		kPreStep_Fade = 0,
		kPreStep_Fading = 1,
		kPreStep_Rolling = 2
	};

	const unsigned int kButtons_AcceptBack = 0x60;
	const int kSceneTransition = 3;
	const float kFadeTime = 0.5f;
	const float kSkipAfter = 2.0f;
}

cOptionsCredits::cOptionsCredits()
{
	m_time = 0.0f;
}

void cOptionsCredits::PreUpdate()
{
	const int step = m_preUpdateStep;
	if (step == kPreStep_Fade)
	{
		m_bPlaying = true;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, kFadeTime, ::eFaderOptions_OverEverything);
		m_preUpdateStep = kPreStep_Fading;
	}
	else if (step == kPreStep_Fading && EmSumoToolNode::IsFadeActive() == 0)
	{
		ToolSceneManager()->HideScene(Hash("GRADS"));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_None, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->StopAllAudioAndDontRestart();
		MoviePlayer2::Initialise(true);
		MoviePlayer2::PlayMovie("credits", false);
		m_time = 0.0f;
		m_preUpdateStep = kPreStep_Rolling;
		NextState();
	}
}

void cOptionsCredits::PostUpdate()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	NextState();
}

void cOptionsCredits::ClearData()
{
	ToolSceneManager()->ShowScene(Hash("GRADS"));
	MoviePlayer2::StopMovie();
	MoviePlayer2::Shutdown();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->RestartAllAudioFromStopDontRestart();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
	m_bPlaying = false;
}

void cOptionsCredits::Finish()
{
	m_bPlaying = false;
	::cFrontEndScene* scene;
	const char* name;
	if (cWorldTourSelectEvent::m_bReturnToWorldTourSelectEvent)
	{
		scene = static_cast<::cFrontEndScene*>(new ::cWorldTourSelectEvent());
		name = "cWorldTourSelectEvent";
	}
	else if (cWorldTourSelectEvent::m_bGoToChapterSelect)
	{
		scene = static_cast<::cFrontEndScene*>(new ::cWorldTourChapterSelect());
		name = "cWorldTourChapterSelect";
	}
	else
	{
		scene = static_cast<::cFrontEndScene*>(new ::cOptions());
		name = "cOptions";
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene(name, scene, kSceneTransition);
}

void cOptionsCredits::TouchMenu_AreaReleased(unsigned int)
{
	if (m_state != kSceneState_Update || !(m_time >= kSkipAfter))
	{
		return;
	}
	ToolSceneManager()->ShowScene(Hash("GRADS"));
	MoviePlayer2::StopMovie();
	MoviePlayer2::Shutdown();
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
	NextState();
}

void cOptionsCredits::Update()
{
	MoviePlayer2::Update();
	const float time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_time;
	m_time = time;
	if (time > kFadeTime && MoviePlayer2::ms_bRunning)
	{
		EmSumoToolNode::ResetFade();
	}
	if (!(m_time > kSkipAfter))
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice) & kButtons_AcceptBack) == 0 &&
		!MoviePlayer2::IsMovieStopped())
	{
		return;
	}
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
	NextState();
}

cOptionsCredits::~cOptionsCredits()
{
}
