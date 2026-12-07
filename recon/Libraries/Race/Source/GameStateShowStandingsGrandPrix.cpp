// The grand prix standings after a round: the "LEADERBOARD_RESULTS" scene, sorted by points
// (SortPlayersForGandPrixStandings), with each racer's total time, total points, name, icon, position change and
// the secondary goal outcome of every round so far. Leaves to state 0xD after the final round, else 0xE (the next
// race).
// The state has no generated members (three bases), so it is read raw with the same layout as
// GameState_ShowResultsGrandPrix: the ITouchMenu base, the IMouseMenu base, the step, the saved input focus, ten
// CSizedStringGen each (times, points, names), a StateTimer, a tap request. The k* names and the locals are
// descriptive guesses.
#include "CSizedStringGen.inl"

#include "CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/GameStateShowResultsGrandPrix.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper g_StandingsGrandPrix_stringsScene;                // 0x00C4FFA8  "POST_RACE_STRINGS"
static CSceneHelper g_LeaderBoard;                       // 0x00C50008  "LEADERBOARD_RESULTS"
extern const unsigned char g_ResultsColour_Player[5][4];                // 0x00A317A8, one per local player

namespace
{
	const unsigned int kNumTextLists = 3;
	const unsigned int kNumTexts = 10;
	const unsigned int kTextSize = 0x40;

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

// the leaderboard scene (the body the PC build shares with GameState_ShowResultsGrandPrix)
void GameState_ShowStandingsGrandPrix::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kLeaderboardResource), ::eResourceType_SumoTool, false);
}

void GameState_ShowStandingsGrandPrix::TouchMenu_AreaReleased(unsigned int)
{
	if (m_step == kStep_Shown)
	{
		m_tapRequest = 1;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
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
	CSceneHelper& scene = g_LeaderBoard;
	switch (m_step)
	{
	case kStep_WaitResources:
		if (g_pResourceManager->IsLoading(SlStringT<char>(kLeaderboardResource)))
		{
			break;
		}
		m_step = kStep_Failed;
		if (!scene.CreateScene("LEADERBOARD_RESULTS", true, 0))
		{
			break;
		}
		scene.SortPlayersForGandPrixStandings();
		scene.HideObject("GP_POST_RACE_RESULTS_", true);
		scene.SetRacerTimesForStandings("GP_P_R_PLAYER_TIME_", m_timeTexts, kTextSize);
		scene.SetRacerPointsTotal("GP_P_R_GP_POINTS_", m_pointsTexts, kTextSize);
		scene.SetRacerNames("GP_P_R_PLAYER_NAME_", m_nameTexts, kTextSize);
		scene.SetRacerImage("GP_P_R_PLAYER_ICON_", false);
		scene.SetRacerDelta("G_P_R_ARROW_");
		scene.HideEmptyRows("GP_P_R_RESULT_BAR_");
		scene.SetRacerSecondaryGoalOutcomesAllRounds("GP_P_R_SECONDARY_GOAL_ICON_");
		scene.HideObject("HI_LIGHT_GROUP", true);
		scene.SetAIPlayerObjectColour("GP_P_R_PLAYER_TIME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GP_P_R_GP_POINTS_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GP_P_R_PLAYER_NAME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GP_P_R_PLAYER_ICON_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GP_P_R_RESULTS_POS_", g_ResultsColour_AI);
		for (int player = 0; player < 5; ++player)
		{
			scene.SetPlayerObjectColour("GP_P_R_PLAYER_NAME_", player, g_ResultsColour_Player[player], 1, 0);
		}
		for (int player = 0; player < 5; ++player)
		{
			scene.SetPlayerObjectColour("GP_POS_PLAYER_ICON_", player, g_ResultsColour_Player[player], 1, 0);
		}
		scene.HideNonHumanRacerObjects("GP_POS_PLAYER_ICON_");
		scene.PlayObjectAnim("GP_STANDINGS", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("GP_STANDINGS");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("LEADERBOARD_RESULTS"), Hash("RESULTS_HEADER_GRAN_PRIX_STANDINGS"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	case kStep_Showing:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Shown;
			m_timer.m_fLimit = kShowTime;
			m_timer.m_fDuration = kShowTime;
			m_timer.m_fElapsed = 0.0f;
		}
		break;
	case kStep_Shown:
		if (m_tapRequest != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) ||
			m_timer.HasExpired())
		{
			m_tapRequest = 0;
			scene.PlayObjectAnim("GP_STANDINGS", "ANIM_OFF_START", "ANIM_OFF_END", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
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
			delete* text;
		}
	}
	ReleaseFocus(m_focus);
}

GameState_ShowStandingsGrandPrix::~GameState_ShowStandingsGrandPrix()
{
}
