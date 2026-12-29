// The grand prix standings after a round: the "LEADERBOARD_RESULTS" scene, sorted by points
// (SortPlayersForGandPrixStandings), with each racer's total time, total points, name, icon, position change and
// the secondary goal outcome of every round so far. Leaves for the podium sequence after the final round, else for
// the reward screen.
#include "CSizedStringGen.h"
#include "CSizedStringGen.inl"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SceneHelper.h"
#include "GameStateShowResultsGrandPrix.h"
#include "VehicleAudioTweaks.h"

namespace
{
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

CSceneHelper g_StandingsGrandPrix_stringsScene;  // 0x00C4FFA8  "POST_RACE_STRINGS"
static CSceneHelper g_LeaderBoard;  // 0x00C50008  "LEADERBOARD_RESULTS"

void GameState_ShowStandingsGrandPrix::OnEnter()
{
	CSizedStringGen** text = m_timeTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i)
		{
			*text++ = new CSizedStringGen(kTextSize);
		}
	}
	CaptureFocus(m_focus);
	OnLoadResources();
	m_step = kStep_Failed;
	if (!g_StandingsGrandPrix_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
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

// loads the leaderboard scene's resource
void GameState_ShowStandingsGrandPrix::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kLeaderboardResource), eResourceType_SumoTool, false);
}

void GameState_ShowStandingsGrandPrix::TouchMenu_AreaReleased(unsigned int)
{
	if (m_step == kStep_Shown)
	{
		m_tapRequest = 1;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
	}
}

void GameState_ShowStandingsGrandPrix::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = dt + m_timer.m_fElapsed;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Update();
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
		if (!g_LeaderBoard.CreateScene("LEADERBOARD_RESULTS", true, 0))
		{
			break;
		}
		g_LeaderBoard.SortPlayersForGandPrixStandings();
		g_LeaderBoard.HideObject("GP_POST_RACE_RESULTS_", true);
		g_LeaderBoard.SetRacerTimesForStandings("GP_P_R_PLAYER_TIME_", m_timeTexts, kTextSize);
		g_LeaderBoard.SetRacerPointsTotal("GP_P_R_GP_POINTS_", m_pointsTexts, kTextSize);
		g_LeaderBoard.SetRacerNames("GP_P_R_PLAYER_NAME_", m_nameTexts, kTextSize);
		g_LeaderBoard.SetRacerImage("GP_P_R_PLAYER_ICON_", false);
		g_LeaderBoard.SetRacerDelta("G_P_R_ARROW_");
		g_LeaderBoard.HideEmptyRows("GP_P_R_RESULT_BAR_");
		g_LeaderBoard.SetRacerSecondaryGoalOutcomesAllRounds("GP_P_R_SECONDARY_GOAL_ICON_");
		g_LeaderBoard.HideObject("HI_LIGHT_GROUP", true);
		g_LeaderBoard.SetAIPlayerObjectColour("GP_P_R_PLAYER_TIME_", g_ResultsColour_AI);
		g_LeaderBoard.SetAIPlayerObjectColour("GP_P_R_GP_POINTS_", g_ResultsColour_AI);
		g_LeaderBoard.SetAIPlayerObjectColour("GP_P_R_PLAYER_NAME_", g_ResultsColour_AI);
		g_LeaderBoard.SetAIPlayerObjectColour("GP_P_R_PLAYER_ICON_", g_ResultsColour_AI);
		g_LeaderBoard.SetAIPlayerObjectColour("GP_P_R_RESULTS_POS_", g_ResultsColour_AI);
		g_LeaderBoard.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", 0, g_ResultsColour_Player[0], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", 1, g_ResultsColour_Player[1], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", 2, g_ResultsColour_Player[2], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", 3, g_ResultsColour_Player[3], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", 4, g_ResultsColour_Player[4], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", 0, g_ResultsColour_Player[0], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", 1, g_ResultsColour_Player[1], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", 2, g_ResultsColour_Player[2], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", 3, g_ResultsColour_Player[3], 1, 0);
		g_LeaderBoard.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", 4, g_ResultsColour_Player[4], 1, 0);
		g_LeaderBoard.HideNonHumanRacerObjects("GP_POS_PLAYER_ICON_");
		g_LeaderBoard.PlayObjectAnim("GP_STANDINGS", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		g_LeaderBoard.WaitObjectAnim("GP_STANDINGS");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("LEADERBOARD_RESULTS"), Hash("RESULTS_HEADER_GRAN_PRIX_STANDINGS"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (g_LeaderBoard.ObjectAnimFinished())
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
			g_LeaderBoard.PlayObjectAnim("GP_STANDINGS", "ANIM_OFF_START", "ANIM_OFF_END", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (g_LeaderBoard.ObjectAnimFinished())
		{
			m_step = kStep_Done;
		}
		break;
	case kStep_Done:
	case kStep_Failed:
		if (IsFinalRoundComplete() != 0)
		{
			Goto(StateID_ShowPodiumSequence);
		}
		else
		{
			Goto(StateID_ShowRewardEarned);
		}
		break;
	}
}

void GameState_ShowStandingsGrandPrix::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	g_LeaderBoard.Release();
	g_StandingsGrandPrix_stringsScene.Release();
	g_pResourceManager->UnloadResource(SlStringT<char>(kLeaderboardResource));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	CSizedStringGen** text = m_timeTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete *text;
		}
	}
	ReleaseFocus(m_focus);
}

GameState_ShowStandingsGrandPrix::~GameState_ShowStandingsGrandPrix()
{
}
