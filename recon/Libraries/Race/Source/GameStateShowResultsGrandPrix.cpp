// The grand prix race results: the camera goes to the best human racer, the announcer reads the results, and the
// "LEADERBOARD_RESULTS" scene shows each racer's time, race points, name, icon and secondary goal outcome. It leaves
// for the standings on continue, a tap or the timer.
#include "GameStateShowResultsGrandPrix.h"
#include "CSizedStringGen.inl"
#include "Audio_Announcer.h"
#include "CSizedStringGen.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameManager.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SceneHelper.h"
#include "VehicleAudioTweaks.h"

namespace
{
	// m_texts: the times (0..9), the points (10..19) and the names (20..29)
	const unsigned int kTimeTexts = 0;
	const unsigned int kPointsTexts = 10;
	const unsigned int kNameTexts = 20;
	const unsigned int kNumTextLists = 3;
	const unsigned int kNumTexts = 10;
	const unsigned int kTextSize = 64;

	enum
	{
		kStep_WaitResources,
		kStep_Showing,
		kStep_Shown,
		kStep_Hiding,
		kStep_Done,
		kStep_Failed
	};

	const float kShowTime = 5.0f;

	const char* const kLeaderboardResource = "ui\\frontend\\Leaderboard\\Leaderboard";
}

CSceneHelper g_ResultsGrandPrix_stringsScene;  // 0x00C4F738  "POST_RACE_STRINGS"
static CSceneHelper g_LeaderBoard;  // 0x00C4F798  "LEADERBOARD_RESULTS"
extern const unsigned char g_ResultsColour_AI[4] = { 255, 255, 255, 255 };  // 0x00A317A4
extern const unsigned char g_ResultsColour_Player[5][4] = {    // one per local player (RGBA)
	{ 0xFF, 0x00, 0xE3, 0xFF },{ 0xFF, 0xFF, 0x00, 0xE3 },{ 0xFF, 0xFF, 0xE3, 0x00 },{ 0xFF, 0x00, 0xFF, 0x00 },{ 0xFF, 0x00, 0x11, 0x88 }
};  // 0x00A317A8

void GameState_ShowResultsGrandPrix::OnEnter()
{
	CaptureFocus(m_focus);
	OnLoadResources();
	CSizedStringGen** text = &m_texts[kTimeTexts];
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i)
		{
			*text++ = new CSizedStringGen(kTextSize);
		}
	}
	Racer* const best = RaceHandler::GetCar(RaceHandler::GetBestHumanRacer());
	RaceHandler::m_pWorld->m_pCameraManager->SetFullscreenCameraToGameCamera(static_cast<int>(best->m_view));
	Announcer::PlayDynamicAudioEvent(DialogueArg_AN_GenRace, DialogueArg_Race_Results, 1, 0);
	m_step = kStep_Failed;
	if (!g_ResultsGrandPrix_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		return;
	}
	m_step = kStep_WaitResources;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	m_tapRequest = 0;
}

void GameState_ShowResultsGrandPrix::TouchMenu_AreaReleased(unsigned int)
{
	if (m_step == kStep_Shown)
	{
		m_tapRequest = 1;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
	}
}

void GameState_ShowResultsGrandPrix::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = m_timer.m_fElapsed + dt;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Update();
	CSceneHelper& scene = g_LeaderBoard;
	switch (m_step)
	{
	case kStep_WaitResources:
	{
		const bool ready = !g_pResourceManager->IsLoading(SlStringT<char>(kLeaderboardResource));
		if (!ready)
		{
			break;
		}
		m_step = kStep_Failed;
		if (!scene.CreateScene("LEADERBOARD_RESULTS", true, 0))
		{
			break;
		}
		scene.HideObject("GP_STANDINGS", true);
		scene.SetRacerTimes("PLAYER_TIME_", &m_texts[kTimeTexts], kTextSize);
		scene.SetRacerPoints("GP_POINTS_", &m_texts[kPointsTexts], kTextSize);
		scene.SetRacerNames("PLAYER_NAME_", &m_texts[kNameTexts], kTextSize);
		scene.SetRacerImage("PLAYER_ICON_", false);
		scene.HideEmptyRows("RESULT_BAR_");
		scene.SetRacerSecondaryGoalOutcomes("SECONDARY_GOAL_ICON_");
		scene.SetAIPlayerObjectColour("PLAYER_TIME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GP_POINTS_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("PLAYER_NAME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("PLAYER_ICON_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("RESULTS_POS_", g_ResultsColour_AI);
		scene.SetPlayerObjectColour("PLAYER_NAME_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_NAME_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_NAME_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_NAME_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_NAME_", 4, g_ResultsColour_Player[4], 1, 0);
		scene.SetPlayerObjectColour("RESULT_POS_PLAYER_ICON_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("RESULT_POS_PLAYER_ICON_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("RESULT_POS_PLAYER_ICON_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("RESULT_POS_PLAYER_ICON_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("RESULT_POS_PLAYER_ICON_", 4, g_ResultsColour_Player[4], 1, 0);
		scene.HideNonHumanRacerObjects("RESULT_POS_PLAYER_ICON_");
		scene.HideObject("HI_LIGHT_GROUP_0", true);
		scene.PlayObjectAnim("GP_POST_RACE_RESULTS_", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("GP_POST_RACE_RESULTS_");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("LEADERBOARD_RESULTS"), Hash("RESULTS_TITLE"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Shown;
			m_timer.Start(kShowTime);
		}
		break;
	case kStep_Shown:
		if (m_tapRequest != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) ||
			m_timer.HasExpired())
		{
			m_tapRequest = 0;
			scene.PlayObjectAnim("GP_POST_RACE_RESULTS_", "KEYFRAME_1", "KEYFRAME_2", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Done;
		}
		break;
	case kStep_Done:
	case kStep_Failed:
		Goto(StateID_ShowStandingsGrandPrix);
		break;
	}
}

void GameState_ShowResultsGrandPrix::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	g_LeaderBoard.Release();
	g_ResultsGrandPrix_stringsScene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	CSizedStringGen** text = &m_texts[kTimeTexts];
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete *text;
		}
	}
	g_pResourceManager->UnloadResource(SlStringT<char>(kLeaderboardResource));
	ReleaseFocus(m_focus);
}

// the leaderboard scene
void GameState_ShowResultsGrandPrix::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kLeaderboardResource), eResourceType_SumoTool, false);
}

GameState_ShowResultsGrandPrix::~GameState_ShowResultsGrandPrix()
{
}
