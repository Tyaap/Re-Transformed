#include "WTEventInfo.h"
#include "CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"

#include "CSizedStringGen.h"

#include "GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"

#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "SlCore/Common/SlStringT.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"

#include "Libraries/Race/Source/Frontend/WTBaseNodeInfo.h"
#include "GameConfig.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/Frontend/cGrandPrixSelect.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper g_PostRaceOptions;                                // 0x00C50278  "DIFFICULTY_SELECT"
const unsigned int g_SelectDifficulty_helpHashes[8] = {            // 0x00C5033C
	Hash("HIGHLIGHT_GP_CCLASS"),
	Hash("HIGHLIGHT_GP_BCLASS"),
	Hash("HIGHLIGHT_GP_ACLASS"),
	Hash("HIGHLIGHT_GP_ASCLASS"),
	Hash("HIGHLIGHT_WT_CCLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_BCLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_ACLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_SCLASS_NO_AI")
};  // 0x00C5033C (per class; +4 with only humans)

namespace
{
	const unsigned int kNumTexts = 2;
	const unsigned int kTextSize = 0x40;

	enum
	{
		kStep_Create,
		kStep_WaitShown,
		kStep_Select,
		kStep_WaitHidden,
		kStep_Leave,
		kStep_Failed,
		kStep_RestartGrandPrix
	};
}

void GameState_ShowSelectDifficulty::OnEnter()
{
	CaptureFocus(m_focus);
	OnLoadResources();
	m_goBack = false;
	m_reselected = false;
	m_maxSelection = 3;
	m_selected = 3;
	if (g_ASNProfile != 0)
	{
		m_selected = g_ASNProfile->m_difficulty;
	}
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		m_texts[i] = new CSizedStringGen(kTextSize);
	}
	m_step = kStep_Create;
	if (RaceHandler::m_pTrack->m_pInfo->m_arena != 0)
	{
		m_step = kStep_Leave;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\C_BUTTON_SELECT"), 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\B_BUTTON_SELECT"), 1, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\A_BUTTON_SELECT"), 2, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\ALL_STAR_BUTTON_SELECT"), 3, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
}

void GameState_ShowSelectDifficulty::DisplayGPInfo()
{
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B9C4C4
	g_PostRaceOptions.ChangeObjectString("GOAL_TEXT", Hash("GRANDPRIX_DESC"), Hash("GOAL_TEXT"));
	g_PostRaceOptions.SetNewTexture("GAME_MODE_ICON", Hash("GameMode_Race.tga"));
	const GPInfo* const grandPrix = GameDatabase::m_pGPInfo[cGrandPrixSelect::m_uiSelectedGP];
	if (grandPrix != 0)
	{
		g_PostRaceOptions.ChangeObjectString("GAME_MODE_TITLE", grandPrix->m_nameHash, Hash("GOAL_TEXT"));
		if (grandPrix->m_bestTime > 0.0f && grandPrix->m_bestTime < kNoTime)
		{
			strcpy_s(m_texts[0]->m_pBuffer, kTextSize, CreateStringFromTimeMS(grandPrix->m_bestTime, false, false));
		}
		else
		{
			strcpy_s(m_texts[0]->m_pBuffer, kTextSize, "--:--:--");
		}
		g_PostRaceOptions.ChangeObjectString("GRAND_PRIX_BEST_TIME_TITLE", m_texts[0]);
	}
	char texture[64];
	sprintf_s(texture, sizeof(texture), "GP_Coin_%s.tga", medals[m_selected]);
	g_PostRaceOptions.SetNewTexture("MEDAL_ICON", texture);
}

void GameState_ShowSelectDifficulty::DisplaySRInfo()
{
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B9C4D4
	const EventInfo* const event = RaceHandler::m_pCurrentEvent;
	g_PostRaceOptions.ChangeObjectString("GAME_MODE_TITLE", event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
	g_PostRaceOptions.SetNewTexture("GAME_MODE_ICON", event->m_sumoToolImageHash);
	g_PostRaceOptions.ChangeObjectString("GOAL_TEXT", Hash("RACE_DESC"), Hash("GOAL_TEXT"));
	char texture[64];
	sprintf_s(texture, sizeof(texture), "Medal_%s_%s.tga", "Generic", medals[m_selected]);
	g_PostRaceOptions.SetNewTexture("MEDAL_ICON", texture);
}

void GameState_ShowSelectDifficulty::OnExit()
{
	g_PostRaceOptions.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		delete m_texts[i];
	}
	ReleaseFocus(m_focus);
}

void GameState_ShowSelectDifficulty::TouchMenu_AreaReleased(unsigned int area)
{
	if (area != m_selected || !m_reselected)
	{
		return;
	}
	m_reselected = false;
	if (g_ASNProfile->m_allStarClass != 0 || area != kClass_AllStar)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
}

// The IMouseMenu override: a click on the selected class confirms it, unless it is the All-Star class while that
// is locked.
void GameState_ShowSelectDifficulty::MouseMenu_AreaClicked(unsigned int area)
{
	if (area == m_selected && (g_ASNProfile->m_allStarClass != 0 || area != kClass_AllStar))
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
}

GameState_ShowSelectDifficulty::~GameState_ShowSelectDifficulty()
{
}

void GameState_ShowSelectDifficulty::DisplayWTInfo()
{
	static const char* positions[10] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH",
		"FINISH_5TH", "FINISH_6TH", "FINISH_7TH", "FINISH_8TH",
		"FINISH_9TH", "FINISH_10TH"
	};  // 0x00B9C4F4
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B9C4E4
	const int chapter = GetSelectedWTChapter();
	const int eventIndex = GetSelectedWTEvent();
	const EventInfo* const event = RaceHandler::m_pCurrentEvent;
	const WTBaseNodeInfo record = GameDatabase::m_pWTChapterInfo[chapter]->m_nodes[eventIndex];
	const WTEventInfo* const info = record.m_pEvent;

	// the bonus experience of the class
	unsigned int bonus = 0;
	switch (m_selected)
	{
	case ::kClass_C:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass]);
		break;
	case ::kClass_B:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 1]);
		break;
	case ::kClass_A:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 2]);
		break;
	case ::kClass_AllStar:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 3]);
		break;
	}
	sprintf_s(m_texts[0]->m_pBuffer, kTextSize, "%d", bonus);
	g_PostRaceOptions.ChangeObjectString("EVENT_XP_POINTS", m_texts[0]);
	g_PostRaceOptions.ChangeObjectString("GAME_MODE_TITLE", event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
	g_PostRaceOptions.SetNewTexture("GAME_MODE_ICON", event->m_sumoToolImageHash);
	g_PostRaceOptions.ChangeObjectString("GOAL_TEXT", static_cast<unsigned int>(info->m_hDDescription), Hash("GOAL_TEXT"));

	if (info->m_timeBased)
	{
		sprintf_s(m_texts[1]->m_pBuffer, kTextSize, "%s",
			::cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(m_selected));
	}
	else
	{
		// the target text with its {n}, {p}, {d} and {t} fields filled in
		const int value = ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(m_selected);
		char number[64];
		sprintf_s(number, sizeof(number), "%d", value);
		SlStringT<char> target(GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), event->m_targetHash));
		target.Replace("{n}", number);
		if (value > 0 && value <= sizeof(positions) / sizeof(positions[0]))
		{
			sprintf_s(number, sizeof(number), "%s", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash(positions[value - 1])));
			target.Replace("{p}", number);
		}
		const unsigned int versusNames[4] = { Hash("VERSUS_EASY"), Hash("VERSUS_MEDIUM"), Hash("VERSUS_HARD"),
											 Hash("VERSUS_EXPERT") };
		const unsigned int tankNames[4] = { Hash("PURSUIT_TANK_EASY"), Hash("PURSUIT_TANK_MEDIUM"),
										   Hash("PURSUIT_TANK_HARD"), Hash("PURSUIT_TANK_EXPERT") };
		target.Replace("{d}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), versusNames[m_selected]));
		target.Replace("{t}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), tankNames[m_selected]));
		target.SetToUpper();
		strcpy_s(m_texts[1]->m_pBuffer, kTextSize, target.AsChar());
	}
	g_PostRaceOptions.ChangeObjectString("EVENT_TARGET", m_texts[1]);
	g_PostRaceOptions.ChangeObjectString("EVENT_GOAL", event->m_objectiveHash, Hash("GOAL_TEXT"));
	char texture[64];
	sprintf_s(texture, sizeof(texture), "Medal_%s_%s.tga", "WorldTour", medals[m_selected]);
	g_PostRaceOptions.SetNewTexture("MEDAL_ICON", texture);

	// a star per class: earned ones lit, the selected one flashing
	const unsigned int starsEarned = record.m_stars;
	for (unsigned int star = 0; star < m_maxSelection + 1; ++star)
	{
		char object[50];
		char from[30];
		char to[30];
		sprintf_s(object, sizeof(object), "STAR_%d", star + 1);
		sprintf_s(from, sizeof(from), "EARNED");
		sprintf_s(to, sizeof(to), "EARNED");
		if (star >= starsEarned)
		{
			if (star > m_selected)
			{
				sprintf_s(from, sizeof(from), "UNEARNED");
				sprintf_s(to, sizeof(to), "UNEARNED");
			}
			else
			{
				sprintf_s(from, sizeof(from), "FLASH_LOOP_START");
				sprintf_s(to, sizeof(to), "FLASH_LOOP_END");
			}
		}
		g_PostRaceOptions.PlayObjectAnim(object, from, from, to, PLAYBACK_LINEAR, -1, true);
	}
}

void GameState_ShowSelectDifficulty::DisplayInfo()
{
	switch (GetGameMode())
	{
	case eGameMode_WorldTour:
		DisplayWTInfo();
		break;
	case eGameMode_SingleRace:
		DisplaySRInfo();
		break;
	case eGameMode_GrandPrix:
		DisplayGPInfo();
		break;
	}
	g_PostRaceOptions.PlayObjectAnim("FLARE_MEDAL", "KEYFRAME_22", "KEYFRAME_26", PLAYBACK_LINEAR, true);
}

void GameState_ShowSelectDifficulty::SetDifficulty(unsigned int move, bool arrived)
{
	char from[50];
	char to[50];
	const char* start;
	const char* end;
	if (move == 0)
	{
		if (m_selected == kClass_AllStar)
		{
			sprintf_s(from, 50, "%d_TO_%d_END", m_selected, m_selected + 1);
		}
		else
		{
			sprintf_s(from, 50, "%d_TO_%d_START", m_selected + 1, m_selected + 2);
		}
		start = from;
		end = from;
	}
	else
	{
		if (move == ::cFrontEndManager::Button_Right)
		{
			sprintf_s(from, 50, "%d_TO_%d_START", m_selected, m_selected + 1);
			sprintf_s(to, 50, "%d_TO_%d_END", m_selected, m_selected + 1);
		}
		else
		{
			sprintf_s(from, 50, "%d_TO_%d_START", m_selected + 2, m_selected + 1);
			sprintf_s(to, 50, "%d_TO_%d_END", m_selected + 2, m_selected + 1);
		}
		start = arrived ? to : from;
		end = to;
	}
	g_PostRaceOptions.PlayObjectAnim("DIFF_SELECT_PANEL", start, end, PLAYBACK_LINEAR, true);
	const int numActive = RaceHandler::m_iNumActiveRacers;
	unsigned int help;
	if (numActive == RaceHandler::GetNumHumanRacers())
	{
		help = m_selected + 4;
	}
	else
	{
		help = m_selected;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_SelectDifficulty_helpHashes[help], Hash("DIFFICULTY_SELECT"));
	g_PostRaceOptions.ShowObject("HILITE", true);
	DisplayInfo();
}

void GameState_ShowSelectDifficulty::TouchMenu_AreaPressed(unsigned int area)
{
	if (area > m_maxSelection)
	{
		return;
	}
	m_reselected = false;
	if (area != m_selected)
	{
		m_selected = area;
		SetDifficulty(0, false);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		return;
	}
	m_reselected = true;
}

void GameState_ShowSelectDifficulty::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(1, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Update();
	switch (m_step)
	{
	case kStep_Create:
	{
		m_step = kStep_Failed;
		if (!g_PostRaceOptions.CreateScene("DIFFICULTY_SELECT", true, 0))
		{
			return;
		}
		g_PostRaceOptions.HideObject("GRAND_PRIX_PANEL", true);
		g_PostRaceOptions.HideObject("PARTY_PLAY_PANEL", true);
		g_PostRaceOptions.HideObject("WORLD_TOUR_PANEL", true);
		switch (GetGameMode())
		{
		case eGameMode_WorldTour:
			g_PostRaceOptions.ShowObject("WORLD_TOUR_PANEL", true);
			break;
		case eGameMode_PartyPlay:
			g_PostRaceOptions.ShowObject("PARTY_PLAY_PANEL", true);
			break;
		case eGameMode_GrandPrix:
			g_PostRaceOptions.ShowObject("GRAND_PRIX_PANEL", true);
			break;
		}
		g_PostRaceOptions.HideObject("HILITE", true);
		g_PostRaceOptions.PlayObjectAnim("MAINGROUP", "OFF", "ON", PLAYBACK_LINEAR, true);
		g_PostRaceOptions.WaitObjectAnim("MAINGROUP");
		if (g_ASNProfile != 0 && g_ASNProfile->m_allStarClass == 0)
		{
			// only three classes until the All-Star class is unlocked
			g_PostRaceOptions.PlayObjectAnim("DIFF_SELECT_POS", "3_OPTIONS", "3_OPTIONS", PLAYBACK_LINEAR, true);
			g_PostRaceOptions.PlayObjectAnim("STARS_GROUP", "3_OPTIONS", "3_OPTIONS", PLAYBACK_LINEAR, false);
			g_PostRaceOptions.HideObject("4_SELECT_ALL_STAR_CLASS", true);
			g_PostRaceOptions.HideObject("STAR_4_MOVE", true);
			m_maxSelection = 2;
		}
		DisplayInfo();
		const int numActive = RaceHandler::m_iNumActiveRacers;
		unsigned int help;
		if (numActive == RaceHandler::GetNumHumanRacers())
		{
			help = m_selected + 4;
		}
		else
		{
			help = m_selected;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("DIFFICULTY_SELECT"), g_SelectDifficulty_helpHashes[help], false, 2, false, "{A}",
			Hash("SELECT"), "{B}", Hash("BACK"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("DIFFICULTY_SELECT"), Hash("TITLE_DIFFICULTY_SELECT"), Hash("SELECTDIFFICULTY"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_step = kStep_WaitShown;
		return;
	}
	case kStep_WaitShown:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && g_PostRaceOptions.ObjectAnimFinished())
		{
			SetDifficulty(::cFrontEndManager::Button_Right, true);
			m_step = kStep_Select;
		}
		return;
	case kStep_Select:
	{
		const unsigned int pad = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if ((pad & ::cFrontEndManager::Button_Accept) != 0)
		{
			if (g_ASNProfile != 0)
			{
				g_ASNProfile->m_difficulty = m_selected;
			}
			if (m_selected <= kClass_AllStar)
			{
				switch (m_selected)
				{
				case ::kClass_C:
					Announcer::PlayAnnouncerShout(HASH_Diffculty_C, 0, 0, 2000);
					break;
				case ::kClass_B:
					Announcer::PlayAnnouncerShout(HASH_Difficulty_B, 0, 0, 2000);
					break;
				case ::kClass_A:
					Announcer::PlayAnnouncerShout(HASH_Difficulty_A, 0, 0, 2000);
					break;
				case ::kClass_AllStar:
					Announcer::PlayAnnouncerShout(HASH_Difficulty_Sclass, 0, 0, 2000);
					break;
				}
			}
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			m_step = kStep_WaitHidden;
			return;
		}
		if ((pad & ::cFrontEndManager::Button_Cancel) != 0)
		{
			m_goBack = true;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			m_step = kStep_WaitHidden;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
			return;
		}
		unsigned int move;
		if ((pad & ::cFrontEndManager::Button_Right) != 0)
		{
			if (m_maxSelection <= m_selected)
			{
				return;
			}
			++m_selected;
			move = ::cFrontEndManager::Button_Right;
		}
		else
		{
			if ((pad & ::cFrontEndManager::Button_Left) == 0 || m_selected == 0)
			{
				return;
			}
			--m_selected;
			move = ::cFrontEndManager::Button_Left;
		}
		SetDifficulty(move, false);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		return;
	}
	case kStep_WaitHidden:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_step = kStep_Leave;
		}
		return;
	case kStep_Leave:
	case kStep_Failed:
		if (m_goBack)
		{
			Goto(StateID_ShowFinalOptionsMenu);
			return;
		}
		if (g_ASNProfile != 0)
		{
			g_ASNProfile->m_difficulty = m_selected;
		}
		g_GameConfig.m_difficulty = m_selected;
		g_GameConfig.m_aiDifficulty = m_selected;
		if (GetGameMode() == eGameMode_GrandPrix && GrandPrixTournament::m_CurrentRound > 1)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->TournamentSetRound(0);
			m_step = kStep_RestartGrandPrix;
			return;
		}
		Goto(StateID_RestartRace);
		return;
	}
}
