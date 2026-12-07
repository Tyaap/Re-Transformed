#include "CSizedStringGen.inl"

#include "CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "HUDManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/GameStateShowResultsGrandPrix.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper g_ResultsSingleRace_stringsScene;                 // 0x00C4FB70  "POST_RACE_STRINGS"
static CSceneHelper g_ResultsSingleRace;                        // 0x00C4FBD0  "WORLD_TOUR_RESULTS"
extern const unsigned char g_ResultsColour_Player[5][4];                // 0x00A317A8, one per local player

namespace
{
	const unsigned int kNumTextLists = 2;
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

	const char* const kResultsResource = "ui\\frontend\\ResultsStandard\\ResultsStandard";
	const char* const kStickersResource = "ui\\frontend\\Stickers\\Stickers";
}

void GameState_ShowResultsSingleRace::OnEnter()
{
	CSizedStringGen** text = m_texts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i)
		{
			*text++ = new CSizedStringGen(kTextSize);
		}
	}
	CaptureFocus(m_focus);
	OnLoadResources();
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();
	m_step = kStep_Failed;
	if (!g_ResultsSingleRace_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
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

// a tap anywhere while the results are up continues
void GameState_ShowResultsSingleRace::TouchMenu_AreaReleased(unsigned int)
{
	if (m_step == kStep_Shown)
	{
		m_tapRequest = 1;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	}
}

void GameState_ShowResultsSingleRace::OnUpdate()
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
		CSceneHelper& scene = g_ResultsSingleRace;
		if (!scene.CreateScene("WORLD_TOUR_RESULTS", true, 0))
		{
			break;
		}
		scene.HideObject("COLUMN_ONE_TITLE", true);
		scene.HideObject("COLUMN_TWO_TITLE", true);
		scene.ChangeObjectString("COLUMN_THREE_TITLE", Hash("RACE_TIME"), Hash("POST_RACE_STRINGS"));
		scene.SetRacerTimes("OUTCOME_", m_texts, kTextSize);
		scene.SetRacerNames("GAMERTAG_", &m_texts[kNumTexts], kTextSize);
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
		scene.HideNonMainHumanRacerObjects("STICKERS_");
		scene.HideNonHumanRacerObjects("PLAYER_ICON_");
		scene.HideEmptyRows("");
		scene.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("MAIN_GROUP");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("WORLD_TOUR_RESULTS"), Hash("RESULTS"), 0, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (g_ResultsSingleRace.ObjectAnimFinished())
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
			g_ResultsSingleRace.PlayObjectAnim("MAIN_GROUP", "ANIM_ON_END", "ANIM_ON_START", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (g_ResultsSingleRace.ObjectAnimFinished())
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

void GameState_ShowResultsSingleRace::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	g_ResultsSingleRace.Release();
	g_ResultsSingleRace_stringsScene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	CSizedStringGen** text = m_texts;
	for (unsigned int list = 0; list < kNumTextLists; ++list)
	{
		for (unsigned int i = 0; i < kNumTexts; ++i, ++text)
		{
			delete* text;
		}
	}
	g_pResourceManager->UnloadResource(SlStringT<char>(kStickersResource));
	g_pResourceManager->UnloadResource(SlStringT<char>(kResultsResource));
	ReleaseFocus(m_focus);
}

// the results and sticker scenes
void GameState_ShowResultsSingleRace::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kResultsResource), ::eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>(kStickersResource), ::eResourceType_SumoTool, false);
}

GameState_ShowResultsSingleRace::~GameState_ShowResultsSingleRace()
{
}
