// The party play race results: the "RESULTS_GENERIC" scene with each racer's gamertag, party play score, points, icon
// and stickers, a "continue" button, then the standings. The k* names and the locals are descriptive guesses.
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"
#include "GameState_ShowResultsPartyPlay.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameManager.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "HUDManager.h"
#include "NetworkFEHelpers.h"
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

CSceneHelper g_ResultsPartyPlay_stringsScene;  // 0x00C4FA08  "POST_RACE_STRINGS"
static CSceneHelper g_ResultsPartyPlay;  // 0x00C4FA68  "RESULTS_GENERIC"

void GameState_ShowResultsPartyPlay::OnEnter()
{
	CaptureFocus(m_focus);
	OnLoadResources();
	CSizedStringGen** text = m_nameTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i)
		{
			*text++ = new CSizedStringGen(kTextSize);
		}
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();
	m_step = kStep_Failed;
	if (g_ResultsPartyPlay_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		m_step = kStep_WaitResources;
	}
}

void GameState_ShowResultsPartyPlay::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_timer.m_fElapsed = m_timer.m_fElapsed + dt;
	CSceneHelper& scene = g_ResultsPartyPlay;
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
		scene.ChangeObjectString("COLUMN_FOUR_TITLE", Hash("POINTS"), Hash("POST_RACE_STRINGS"));
		scene.SetRacerNames("GAMERTAG_", m_nameTexts, kTextSize);
		CSizedStringGen** scores = m_scoreTexts;
		for (int row = 0; row < RaceHandler::m_iNumActiveRacers; ++row)
		{
			char object[64];
			GetPartyPlayScoreValue(scene.m_order[row], scores[row]);
			sprintf_s(object, sizeof(object), "OUTCOME_%d", row + 1);
			scene.ChangeObjectString(object, scores[row]);
		}
		scene.SetRacerPoints("POINTS_NUMBER_", m_pointsTexts, kTextSize);
		scene.SetRacerImage("PLAYER_IMAGE_", false);
		scene.SetAIPlayerObjectColour("POS_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("GAMERTAG_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("OUTCOME_", g_ResultsColour_AI);
		scene.SetAIPlayerObjectColour("POINTS_NUMBER_", g_ResultsColour_AI);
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
		if (Network_IsNetworkGame())
		{
			scene.HideNonHumanRacerObjects("STICKERS_");
		}
		else
		{
			scene.HideNonMainHumanRacerObjects("STICKERS_");
		}
		scene.HideNonHumanRacerObjects("PLAYER_ICON_");
		scene.HideEmptyRows("");
		scene.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("MAIN_GROUP");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("RESULTS"), 0, 1, 0);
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
			m_timer.m_fLimit = kShowTime;
			m_timer.m_fDuration = kShowTime;
			m_timer.m_fElapsed = 0.0f;
		}
		break;
	case kStep_Shown:
		if (InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_timer.HasExpired())
		{
			scene.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_END", "ANIM_ON_START", PLAYBACK_LINEAR, true);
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
		Goto(StateID_ShowStandingsPartyPlay);
		break;
	}
}

void GameState_ShowResultsPartyPlay::OnExit()
{
	g_ResultsPartyPlay.Release();
	g_ResultsPartyPlay_stringsScene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	CSizedStringGen** text = m_nameTexts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete *text;
		}
	}
	g_pResourceManager->UnloadResource(SlStringT<char>(kStickersResource));
	g_pResourceManager->UnloadResource(SlStringT<char>(kResultsResource));
	ReleaseFocus(m_focus);
}

// loads the results and sticker scenes
void GameState_ShowResultsPartyPlay::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kResultsResource), eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>(kStickersResource), eResourceType_SumoTool, false);
}
