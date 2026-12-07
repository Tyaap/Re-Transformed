
#include "CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"

#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "CSizedStringGen.inl"
#include "AnimSequenceManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "PartyManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"

#include "PopupHelper_functions.h"
#include <float.h>
#include <stdio.h>
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The time attack results screen, laid out like the single race one (GameStateShowResultsSingleRace.cpp): the
// step, the saved input focus, twenty texts for the leaderboard rows, three more (track name, best time, new
// best time), the timer, the new-best flag, the leaderboard read state and a tap request.
// Entering: the texts are made (0x40 characters each), the input focus is taken, the resources load and the
// POST_RACE_STRINGS scene is made in the screen's scene helper; when that works the step goes to 0 and the
// screen takes the whole touch screen as one area and the mouse and touch menus.
// The screen's resource: the standard results UI (type 4, not loaded at once).
// Leaving: the touch menu stops, the touch areas and the mouse menu go, both scenes (the strings and the
// results) are released, the button bar goes, the texts are deleted, the results UI is unloaded and the input
// focus given back.
// The screen's steps: wait for the results UI and make the mini leaderboard scene; when the network is there
// read the track's time trial board (the mirrored boards follow the normal ones), first around the player then
// from the top, else show the offline board; then show it all: the board rows, the track name, the best time
// (and the new best when it was beaten), the player's place icons, the medal now and the next one, the continue
// button and the success / fail jingle; after the show a new best plays its panel (and a medal earned on the way
// updates the track's staff ghost level and plays the medal pass), else a medal earned plays its pass; the screen
// then stays for twenty seconds (or to a skip / tap) and goes off; the screen fades and the animation sequence
// starts before the state leaves (to 0xE).

CSceneHelper g_ResultsTimeAttack_stringsScene;                            // 0x00C4FCD8  "POST_RACE_STRINGS"

namespace
{
	const unsigned int kTextSize = 0x40;

	enum
	{
		kStep_WaitResources,
		kStep_StartRead,
		kStep_Reading,
		kStep_NoBoard,
		kStep_Show,
		kStep_ShowFromKeyframe,
		kStep_Showing,
		kStep_Shown,
		kStep_MedalPass,
		kStep_NewBest,
		kStep_Hiding,
		kStep_StartSequence,
		kStep_Fade,
		kStep_Fading,
		kStep_Leave
	};

	const int kBoardFilter = 4;
	const int kMirroredBoards = 0x14;
	const int kRows = 5;
	const int kMedals = 4;
	const float kShowTime = 20.0f;
}

static CSceneHelper g_TimeAttackLeaderBoards;                              // 0x00C4FD38  "TIME_ATTACK_MINI_LEADERBOARD"
#define g_ResultsTimeAttack_scene g_TimeAttackLeaderBoards  // the same object

extern const unsigned char g_ResultsColour_Player[5][4];                    // 0x00A317A8, one per local player

void GameState_ShowResultsTimeAttack::OnEnter()
{
	for (unsigned int i = 0; i < 20; ++i)
	{
		m_texts[i] = new CSizedStringGen(kTextSize);
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		(&m_pTrackNameText)[i] = new CSizedStringGen(kTextSize);
	}
	CaptureFocus(m_focus);
	OnLoadResources();
	m_step = kStep_Leave;
	if (!g_ResultsTimeAttack_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		return;
	}
	m_newBest = 0;
	m_step = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	m_tapRequest = 0;
}

// a tap anywhere while the results stay up (or a medal passes) continues
void GameState_ShowResultsTimeAttack::TouchMenu_AreaReleased(unsigned int)
{
	if (m_step == kStep_MedalPass || m_step == kStep_Shown)
	{
		m_tapRequest = 1;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	}
}

void GameState_ShowResultsTimeAttack::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\ResultsStandard\\ResultsStandard"), ::eResourceType_SumoTool, false);
}

void GameState_ShowResultsTimeAttack::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Leave)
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
		const bool ready = !g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\ResultsStandard\\ResultsStandard"));
		if (!ready)
		{
			break;
		}
		m_step = kStep_Leave;
		if (!g_ResultsTimeAttack_scene.CreateScene("TIME_ATTACK_MINI_LEADERBOARD", true, 0))
		{
			break;
		}
		g_ResultsTimeAttack_scene.HideObject("MULTIPLAYER_LEADERBOARDS", true);
		g_ResultsTimeAttack_scene.HideObject("TIME_ATTACK_OFFLINE", true);
		m_tableSize = kRows;
		m_showOnline = 0;
		if (!PartyManager::IsNetworkAvailableForMaster(false))
		{
			m_step = kStep_Show;
			break;
		}
		const int board = RaceHandler::m_pTrack->m_pInfo->m_networkId + (g_GameConfig.m_mirrored != 0 ? kMirroredBoards : -1);
		m_firstRead = 1;
		m_board = board;
		m_step = kStep_StartRead;
		PopupHelper::PlayOnLoadSaveIcon();
		break;
	}
	case kStep_StartRead:
		m_step = Leaderboards_StartRead(kBoardFilter, m_board, m_firstRead) != -1 ? kStep_Reading : kStep_NoBoard;
		break;
	case kStep_Reading:
	{
		const int result = Leaderboards_UpdateRead(kBoardFilter, m_board, m_firstRead);
		if (result == 1)
		{
			const int size = Leaderboards_GetTableSize(m_firstRead);
			m_tableSize = size;
			if (m_firstRead == 1)
			{
				m_firstRead = 0;
				m_step = kStep_StartRead;
			}
			else
			{
				m_step = kStep_Show;
				m_showOnline = size != 0;
			}
		}
		else if (result == -1)
		{
			m_step = kStep_NoBoard;
		}
		break;
	}
	case kStep_NoBoard:
		m_showOnline = 0;
		m_step = kStep_Show;
		break;
	case kStep_Show:
	{
		PopupHelper::PlayOffLoadSaveIcon();
		g_ResultsTimeAttack_scene.PlayObjectAnim("MAIN_GROUP", "OFF", "ON", PLAYBACK_LINEAR, true);
		g_ResultsTimeAttack_scene.WaitObjectAnim("MAIN_GROUP");
		g_ResultsTimeAttack_scene.SetTimeTrialStats("RANK_ON_", "GAMERTAG_ON_", "TIME_ON_", "SPLIT_TIME_ON_", "CHAR_PIC_ON_", "ARROW_ON_%d_STATE",
			m_showOnline, m_texts, kTextSize);
		g_ResultsTimeAttack_scene.LockElement("TIME_ATTACK_ONLINE");
		char name[64];
		for (int i = 1; i < 6; ++i)
		{
			sprintf_s(name, 0x40, "ARROW_ON_%d_STATE", i);
			g_ResultsTimeAttack_scene.LockElement(name);
			sprintf_s(name, 0x40, "ARROW_ON_%d", i);
			g_ResultsTimeAttack_scene.LockElement(name);
			sprintf_s(name, 0x40, "BLUE_CIRCLE_ON_%d", i);
			g_ResultsTimeAttack_scene.LockElement(name);
			sprintf_s(name, 0x40, "WHITE_CIRCLE_ON_%d", i);
			g_ResultsTimeAttack_scene.LockElement(name);
		}
		g_ResultsTimeAttack_scene.SetTrackName("HEADER", m_pTrackNameText, kTextSize);
		const float oldBest = GetOldBestCurrentTimeTrialTime();
		const float best = GetBestCurrentTimeTrialTime();
		g_ResultsTimeAttack_scene.HideObject("BEST_TIME_NEW", true);
		const char* bestName;
		CSizedStringGen* bestText;
		if (oldBest > best || (oldBest <= 0.0f && best != static_cast<double>(kNoTime)) || (oldBest == static_cast<double>(kNoTime) && best != static_cast<double>(kNoTime)))
		{
			m_newBest = 1;
			g_ResultsTimeAttack_scene.SetOldBestCurrentTimeTrialTime("BEST_TIME", m_pBestTimeText, kTextSize);
			bestText = m_pNewBestTimeText;
			bestName = "BEST_TIME_NEW";
		}
		else
		{
			bestText = m_pBestTimeText;
			bestName = "BEST_TIME";
		}
		g_ResultsTimeAttack_scene.SetBestCurrentTimeTrialTime(bestName, bestText, kTextSize);
		g_ResultsTimeAttack_scene.HideNonHumanRacerObjects("ICON_");
		if (!PartyManager::IsNetworkAvailableForMaster(false))
		{
			char icon[64];
			sprintf_s(icon, 0x40, "ICON_%d", GetPlayerTimeTrialPosition(0) + 1);
			g_ResultsTimeAttack_scene.SetObjectColour(icon, g_ResultsColour_Player[0]);
			for (int i = 1; i < 6; ++i)
			{
				if (i != GetPlayerTimeTrialPosition(0) + 1)
				{
					sprintf_s(icon, 0x40, "ICON_%d", i);
					g_ResultsTimeAttack_scene.HideObject(icon, true);
				}
			}
		}
		const TrackInfo* const info = RaceHandler::m_pTrack->m_pInfo;
		const int level = g_GameConfig.m_mirrored != 0 ? info->m_staffGhostLevelMirrored : info->m_staffGhostLevel;
		g_ResultsTimeAttack_scene.SetTimeTrialMedalIcon("MEDAL_ICON_0", kMedals - level);
		g_ResultsTimeAttack_scene.SetTimeTrialMedalIcon("NEXT_MEDAL_ICON", GetPlayerTimeTrialPosition(0));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayJingle(SlAudio_Wwise::GetIDFromString(m_newBest != 0 ? "Play_jing_Jingle_Success" : "Play_jing_Jingle_Fail"),
			OutputRouting_Main);
		m_step = kStep_Showing;
		break;
	}
	case kStep_ShowFromKeyframe:
		if (g_ResultsTimeAttack_scene.ObjectAnimFinished())
		{
			g_ResultsTimeAttack_scene.PlayObjectAnim("MAIN_GROUP", "KEYFRAME_1", "ON", PLAYBACK_LINEAR, true);
			m_step = kStep_Showing;
		}
		break;
	case kStep_Showing:
		if (g_ResultsTimeAttack_scene.ObjectAnimFinished())
		{
			char name[64];
			for (int i = 1; i < 6; ++i)
			{
				sprintf_s(name, 0x40, "ARROW_ON_%d_STATE", i);
				g_ResultsTimeAttack_scene.UnlockElement(name);
				sprintf_s(name, 0x40, "ARROW_ON_%d", i);
				g_ResultsTimeAttack_scene.UnlockElement(name);
				sprintf_s(name, 0x40, "BLUE_CIRCLE_ON_%d", i);
				g_ResultsTimeAttack_scene.UnlockElement(name);
				sprintf_s(name, 0x40, "WHITE_CIRCLE_ON_%d", i);
				g_ResultsTimeAttack_scene.UnlockElement(name);
			}
			g_ResultsTimeAttack_scene.UnlockElement("TIME_ATTACK_ONLINE");
			m_step = kStep_Shown;
			m_timer.m_fLimit = kShowTime;
			m_timer.m_fDuration = kShowTime;
			m_timer.m_fElapsed = 0.0f;
			if (m_newBest != 0)
			{
				g_ResultsTimeAttack_scene.ShowObject("BEST_TIME_NEW", true);
				g_ResultsTimeAttack_scene.PlayObjectAnim("BEST_TIME_PANEL", "ANIM_START", "ANIM_END", PLAYBACK_LINEAR, true);
				g_ResultsTimeAttack_scene.WaitObjectAnim("BEST_TIME_PANEL");
				m_step = kStep_NewBest;
				break;
			}
			const TrackInfo* const info = RaceHandler::m_pTrack->m_pInfo;
			const int level = g_GameConfig.m_mirrored != 0 ? info->m_staffGhostLevelMirrored : info->m_staffGhostLevel;
			if (static_cast<unsigned int>(GetPlayerTimeTrialPosition(0)) < static_cast<unsigned int>(kMedals - level))
			{
				g_ResultsTimeAttack_scene.PlayObjectAnim("MEDAL_GROUP", "PASS_START", "PASS_END", PLAYBACK_LINEAR, true);
				g_ResultsTimeAttack_scene.WaitObjectAnim("MEDAL_GROUP");
				m_step = kStep_MedalPass;
			}
		}
		break;
	case kStep_NewBest:
		if (g_ResultsTimeAttack_scene.ObjectAnimFinished())
		{
			g_ResultsTimeAttack_scene.PlayObjectAnim("BEST_TIME_PANEL", "LOOP_START", "LOOP_START", "LOOP_END", PLAYBACK_LINEAR, -1, true);
			TrackInfo* const info = RaceHandler::m_pTrack->m_pInfo;
			const int level = g_GameConfig.m_mirrored != 0 ? info->m_staffGhostLevelMirrored : info->m_staffGhostLevel;
			if (static_cast<unsigned int>(GetPlayerTimeTrialPosition(0)) < static_cast<unsigned int>(kMedals - level))
			{
				if (g_GameConfig.m_mirrored != 0)
				{
					info->m_staffGhostLevelMirrored = kMedals - GetPlayerTimeTrialPosition(0);
				}
				else
				{
					info->m_staffGhostLevel = kMedals - GetPlayerTimeTrialPosition(0);
				}
				g_ResultsTimeAttack_scene.PlayObjectAnim("MEDAL_GROUP", "PASS_START", "PASS_END", PLAYBACK_LINEAR, true);
				g_ResultsTimeAttack_scene.WaitObjectAnim("MEDAL_GROUP");
				m_step = kStep_MedalPass;
				break;
			}
			m_step = kStep_Shown;
		}
		break;
	case kStep_MedalPass:
		if (m_tapRequest != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || g_ResultsTimeAttack_scene.ObjectAnimFinished())
		{
			m_tapRequest = 0;
			m_step = kStep_Shown;
		}
		break;
	case kStep_Shown:
		if (m_tapRequest != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_timer.HasExpired())
		{
			m_tapRequest = 0;
			g_ResultsTimeAttack_scene.PlayObjectAnim("MAIN_GROUP", "OFF_START", "OFF_END", PLAYBACK_LINEAR, false);
			g_ResultsTimeAttack_scene.WaitObjectAnim("MAIN_GROUP");
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (g_ResultsTimeAttack_scene.ObjectAnimFinished())
		{
			m_step = kStep_Fade;
		}
		break;
	case kStep_Fade:
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 1.0f, ::eFaderOptions_OverEverything);
		m_step = kStep_Fading;
		break;
	case kStep_Fading:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			g_AnimSequence.OnEnter();
			m_step = kStep_StartSequence;
		}
		break;
	case kStep_StartSequence:
	case kStep_Leave:
		g_AnimSequence.OnEnter();
		Goto(StateID_ShowRewardEarned);
		break;
	}
}

GameState_ShowResultsTimeAttack::~GameState_ShowResultsTimeAttack()
{
}

void GameState_ShowResultsTimeAttack::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	g_ResultsTimeAttack_stringsScene.Release();
	g_ResultsTimeAttack_scene.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	for (unsigned int i = 0; i < 20; ++i)
	{
		delete m_texts[i];
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		delete (&m_pTrackNameText)[i];
	}
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\ResultsStandard\\ResultsStandard"));
	ReleaseFocus(m_focus);
}
