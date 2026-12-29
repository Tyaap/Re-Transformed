// The online (matchmaking) race results: the "RESULTS_GENERIC" scene with each racer's party play score, gamertag,
// online points change, icon and stickers; it is shown for five seconds (no button) and then leaves to state 0xE. The
// k* names and the locals are descriptive guesses.
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"
#include "GameState_ShowResultsMatchMaking.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "HUDManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "SceneHelper.h"
#include "GameStateShowResultsGrandPrix.h"
#include "VehicleAudioTweaks.h"
#include <stdio.h>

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

	const char* const kResultsResource = "ui\\frontend\\ResultsStandard\\ResultsStandard";
	const char* const kStickersResource = "ui\\frontend\\Stickers\\Stickers";
}

CSceneHelper g_ResultsMatchMaking_stringsScene;  // 0x00C4F8A0  "POST_RACE_STRINGS"
static CSceneHelper g_MatchMaking;  // 0x00C4F900  "RESULTS_GENERIC"

void GameState_ShowResultsMatchMaking::OnEnter()
{
	CaptureFocus(m_focus);
	OnLoadResources();
	CSizedStringGen** text = m_scoreTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i)
		{
			*text++ = new CSizedStringGen(kTextSize);
		}
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();
	m_step = kStep_Failed;
	if (g_ResultsMatchMaking_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		m_step = kStep_WaitResources;
	}
}

void GameState_ShowResultsMatchMaking::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kResultsResource), eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>(kStickersResource), eResourceType_SumoTool, false);
}

void GameState_ShowResultsMatchMaking::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = m_timer.m_fElapsed + dt;
	CSceneHelper& scene = g_MatchMaking;
	switch (m_step)
	{
	case kStep_WaitResources:
	{
		const bool ready = !g_pResourceManager->IsLoading(SlStringT<char>(kResultsResource)) &&
			!g_pResourceManager->IsLoading(SlStringT<char>(kStickersResource));
		if (!ready)
		{
			break;
		}
		m_step = kStep_Failed;
		if (!scene.CreateScene("RESULTS_GENERIC", true, 0))
		{
			break;
		}
		scene.HideObject("COLUMN_ONE_TITLE", true);
		scene.HideObject("COLUMN_TWO_TITLE", true);
		scene.ChangeObjectString("COLUMN_THREE_TITLE", GetPartyPlayScoreHeading());
		scene.ChangeObjectString("COLUMN_FOUR_TITLE", Hash("ONLINE_POINTS"), Hash("POST_RACE_STRINGS"));
		CSizedStringGen** scores = m_scoreTexts;
		for (int row = 0; row < RaceHandler::m_iNumActiveRacers; ++row)
		{
			char object[64];
			GetPartyPlayScoreValue(scene.m_order[row], scores[row]);
			sprintf_s(object, sizeof(object), "OUTCOME_%d", row + 1);
			scene.ChangeObjectString(object, scores[row]);
		}
		scene.SetRacerNames("GAMERTAG_", m_nameTexts, kTextSize);
		scene.SetRacerOnlinePoints("POINTS_NUMBER_", m_pointsTexts, kTextSize);
		scene.SetRacerImage("PLAYER_IMAGE_", false);
		scene.SetAIPlayerObjectColour("POS_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GAMERTAG_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("OUTCOME_", g_ResultsColour_AI);
		scene.SetPlayerObjectColour("PLAYER_ICON_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_ICON_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_ICON_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_ICON_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("PLAYER_ICON_", 4, g_ResultsColour_Player[4], 1, 0);
		scene.SetPlayerObjectColour("GAMERTAG_", 0, g_ResultsColour_Player[0], 1, 0);
		scene.SetPlayerObjectColour("GAMERTAG_", 1, g_ResultsColour_Player[1], 1, 0);
		scene.SetPlayerObjectColour("GAMERTAG_", 2, g_ResultsColour_Player[2], 1, 0);
		scene.SetPlayerObjectColour("GAMERTAG_", 3, g_ResultsColour_Player[3], 1, 0);
		scene.SetPlayerObjectColour("GAMERTAG_", 4, g_ResultsColour_Player[4], 1, 0);
		scene.SetRacerSticker("STICKER_1_", 0);
		scene.SetRacerSticker("STICKER_2_", 1);
		scene.SetRacerSticker("STICKER_3_", 2);
		scene.HideNonHumanRacerObjects("STICKERS_");
		scene.HideNonHumanRacerObjects("PLAYER_ICON_");
		scene.HideEmptyRows("");
		scene.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("MAIN_GROUP");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("RESULTS"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Shown;
			m_timer.m_fDuration = kShowTime;
			m_timer.m_fElapsed = 0.0f;
			m_timer.m_fLimit = kShowTime;
		}
		break;
	case kStep_Shown:
		if (m_timer.m_fLimit <= m_timer.m_fElapsed)
		{
			scene.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_END", "ANIM_ON_START", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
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
		Goto(StateID_ShowRewardEarned);
		break;
	}
}

void GameState_ShowResultsMatchMaking::OnExit()
{
	g_MatchMaking.Release();
	g_ResultsMatchMaking_stringsScene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	CSizedStringGen** text = m_scoreTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete *text;
		}
	}
	g_pResourceManager->UnloadResource(SlStringT<char>(kResultsResource));
	g_pResourceManager->UnloadResource(SlStringT<char>(kStickersResource));
	ReleaseFocus(m_focus);
}
