// The party play standings between rounds: the "PARTY_PLAY" scene with each racer's name, party play points total,
// icon, position change and stickers, and a "continue" button.
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"
#include "GameState_ShowStandingsPartyPlay.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SceneHelper.h"
#include "GameStateShowResultsGrandPrix.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const unsigned int kNumTextLists = 2;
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
	const char* const kStickersResource = "ui\\frontend\\Stickers\\Stickers";
}

CSceneHelper g_StandingsPartyPlay_stringsScene;  // 0x00C4FE40  "POST_RACE_STRINGS"
static CSceneHelper g_StandingsPartyPlay;  // 0x00C4FEA0  "PARTY_PLAY"

void GameState_ShowStandingsPartyPlay::OnEnter()
{
	CSizedStringGen** text = m_nameTexts;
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
	if (g_StandingsPartyPlay_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		m_step = kStep_WaitResources;
	}
}

void GameState_ShowStandingsPartyPlay::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kLeaderboardResource), eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>(kStickersResource), eResourceType_SumoTool, false);
}

void GameState_ShowStandingsPartyPlay::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = m_timer.m_fElapsed + dt;
	CSceneHelper& scene = g_StandingsPartyPlay;
	switch (m_step)
	{
	case kStep_WaitResources:
	{
		const bool ready = !g_pResourceManager->IsLoading(SlStringT<char>(kLeaderboardResource)) &&
			!g_pResourceManager->IsLoading(SlStringT<char>(kStickersResource));
		if (!ready)
		{
			break;
		}
		m_step = kStep_Failed;
		if (!scene.CreateScene("PARTY_PLAY", true, 0))
		{
			break;
		}
		scene.ChangeObjectString("STANDINGS_POINTS_HEADER", Hash("POINTS"), Hash("PARTY_PLAY"));
		scene.SetRacerNames("STANDINGS_PLAYER_NAME_", m_nameTexts, kTextSize);
		scene.SetRacerPointsTotal("PARTY_PLAY_POINTS_", m_pointsTexts, kTextSize);
		scene.SetRacerImage("STANDINGS_PLAYER_ICON_", false);
		scene.SetRacerDelta("STANDINGS_ARROW_");
		scene.SetRacerSticker("STICKER_1_BAR_", 0);
		scene.SetRacerSticker("STICKER_2_BAR_", 1);
		scene.SetRacerSticker("STICKER_3_BAR_", 2);
		scene.SetAIPlayerObjectColour("STANDINGS_PLAYER_NAME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("PARTY_PLAY_POINTS_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("STANDINGS_ARROW_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("STANDINGS_RESULTS_POS_", g_ResultsColour_AI);
		scene.SetPlayerObjectColour("STANDINGS_POS_PLAYER_ICON_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_POS_PLAYER_ICON_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_POS_PLAYER_ICON_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_POS_PLAYER_ICON_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_POS_PLAYER_ICON_", 4, g_ResultsColour_Player[4], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_PLAYER_NAME_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_PLAYER_NAME_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_PLAYER_NAME_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_PLAYER_NAME_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("STANDINGS_PLAYER_NAME_", 4, g_ResultsColour_Player[4], 1, 0);
		if (Network_IsNetworkGame())
		{
			scene.HideNonHumanRacerObjects("STANDINGS_STICKERS_");
		}
		else
		{
			scene.HideNonMainHumanRacerObjects("STANDINGS_STICKERS_");
		}
		scene.HideNonHumanRacerObjects("STANDINGS_POS_PLAYER_ICON_");
		scene.HideEmptyRows("STANDINGS_RESULT_BAR_");
		scene.HideObject("HI_LIGHT_GROUP", true);
		scene.PlayObjectAnim("STANDINGS", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("STANDINGS");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("ROUND_STANDINGS"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_step = kStep_Shown;
			m_timer.Start(kShowTime);
		}
		break;
	case kStep_Shown:
		if (InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_timer.HasExpired())
		{
			scene.PlayObjectAnim("STANDINGS", "ANIM_OFF_START", "ANIM_OFF_END", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && scene.ObjectAnimFinished())
		{
			m_step = kStep_Done;
		}
		break;
	case kStep_Done:
	case kStep_Failed:
		Goto(StateID_ShowRewardEarned);
		break;
	}
}

void GameState_ShowStandingsPartyPlay::OnExit()
{
	g_StandingsPartyPlay.Release();
	g_StandingsPartyPlay_stringsScene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	g_pResourceManager->UnloadResource(SlStringT<char>(kStickersResource));
	g_pResourceManager->UnloadResource(SlStringT<char>(kLeaderboardResource));
	CSizedStringGen** text = m_nameTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete *text;
		}
	}
	ReleaseFocus(m_focus);
}
