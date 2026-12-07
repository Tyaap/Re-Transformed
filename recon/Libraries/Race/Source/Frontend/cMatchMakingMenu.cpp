// The online play list selection (scene MATCHMAKING_PLAYLIST_SELECT): a 3 x 2 grid of play lists (only
// the first row is shown: race and play lists 9 and 10) with the player's record for the highlighted
// one, its rank from the leaderboards and the mini leaderboard. Confirm goes on to the lobby, back (or a
// lost connection) to the main menu. On the way in, a play list left without finishing (the user's
// "played" flag) costs a penalty: the game counted as played and the rating lowered, written to the
// leaderboard.
// Members: going back; texts for wins, games played, win / loss ratio, top three finishes, the rank, and
// the offline rank ("-"); the leaderboard state (1 start a read, 2 reading, 3 done, 4 failed); three
// cached records of 0x14 bytes (rank, score, wins, top three, played; the rank -1 until read); the play
// list on entry; the leaderboard (2); leave for the main menu; a write pending; a read started here;
// finished with the leaderboards.
// The profile keeps 0x14 bytes per play list: rank, score, wins, games played, top three finishes.
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/UserManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMatchMakingMenu.h"
#include "cMiniLeaderboard.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/NetBoardsUserData.h"
#include "cPartyPlayChooseNetType.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cMatchMakingMenu::m_uiSelectedPos;                             // 0x00C52610
// zero-initialised data of this file (formerly mirrored from the executable)
// the controller scene's objects and texts, hashed (not read by this file; the name is a guess)
unsigned int g_DrcSceneObjects[32] =
{
	Hash("DRC"),
	Hash("DRC\\MAINGROUP"),
	Hash("DRC\\CONTROLS_CHANGED_TEXT"),
	Hash("DRC\\CONTROLLER_TEXT"),
	Hash("DRC\\BUTTON_TEXT"),
	Hash("DRC\\DRC_GROUP"),
	Hash("DRC\\REM_GROUP"),
	Hash("DRC\\REMNUM_GROUP"),
	Hash("DRC\\CLASSIC_GROUP"),
	Hash("DRC\\PRO_GROUP"),
	Hash("DRC\\UNSUPPORTED_GROUP"),
	Hash("CONTROLS_CHANGED_P1"),
	Hash("CONTROLS_CHANGED_P2"),
	Hash("CONTROLS_CHANGED_P3"),
	Hash("CONTROLS_CHANGED_P4"),
	Hash("CONTROLS_CHANGED_P5"),
	Hash("CONTROLLER_DISCONNECTED_P1"),
	Hash("CONTROLLER_DISCONNECTED_P2"),
	Hash("CONTROLLER_DISCONNECTED_P3"),
	Hash("CONTROLLER_DISCONNECTED_P4"),
	Hash("CONTROLLER_DISCONNECTED_P5"),
	Hash("CONTROLLER_DRC"),
	Hash("CONTROLLER_REM"),
	Hash("CONTROLLER_REM_NUM"),
	Hash("CONTROLLER_CLASSIC"),
	Hash("CONTROLLER_PRO"),
	Hash("CONTROLS_UNSUPPORTED"),
	Hash("RENOVE_CONTROLLER"),
	Hash("OFF"),
	Hash("ON"),
	Hash("OFF_START"),
	Hash("OFF_END")
};    // 0x00C523C0
unsigned int g_cMatchMakingMenu_HelpTexts[3] =
{
	Hash("HIGHLIGHT_MATCH_RACE"),
	Hash("HIGHLIGHT_MATCH_ARENA"),
	Hash("HIGHLIGHT_MATCH_LUCKYDIP")
};      // 0x00C52654

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them, waiting for the leaderboard write.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1,
		kPostStep_Writing = 2
	};

	// Guessed: the names.
	enum
	{
		kCache_Rank = 0,
		kCache_Score = 1,
		kCache_Wins = 2,
		kCache_TopThree = 3,
		kCache_Played = 4
	};

	// Guessed: the names.
	enum
	{
		kStat_Rank = 0,
		kStat_Score = 1,
		kStat_Wins = 2,
		kStat_Played = 3,
		kStat_TopThree = 4
	};

	const int kMatchmakingBoard = 2;
}

cMatchMakingMenu::cMatchMakingMenu()
{
	m_back = 0;
	cPartyPlayChooseNetType::m_bIsLocal = false;
	m_pWins = new CSizedStringGen(0x1E);
	m_pGamesPlayed = new CSizedStringGen(0x1E);
	m_pRatio = new CSizedStringGen(0x1E);
	m_pRankNumber = new CSizedStringGen(0x1E);
	m_pTopThree = new CSizedStringGen(0x1E);
	m_pRank = new CSizedStringGen(5);
	m_entryPos = cMatchMakingMenu::m_uiSelectedPos;
	m_entryPos2 = cMatchMakingMenu::m_uiSelectedPos;
	m_board = kMatchmakingBoard;
	m_boardState = cMatchMakingMenuBoardState_Done;
	memset(m_cache, 0, sizeof(m_cache));
	m_cache[0][kCache_Rank] = -1;
	m_cache[1][kCache_Rank] = -1;
	m_cache[2][kCache_Rank] = -1;
	m_toMainMenu = 0;
	m_writing = 0;
	m_boardsDone = 0;
	m_readStarted = 0;
}

cMatchMakingMenu::~cMatchMakingMenu()
{
	delete m_pWins;
	delete m_pGamesPlayed;
	delete m_pRatio;
	delete m_pRankNumber;
	delete m_pTopThree;
	delete m_pRank;
}

// the "network connection lost" popup closed: back to the main menu
void cMatchMakingMenu_OnNetworkLostClosed(void* data, int button)
{
	(void)button;
	if (data != 0)
	{
		::cMatchMakingMenu* const menu = static_cast<::cMatchMakingMenu*>(data);
		menu->m_toMainMenu = 1;
		menu->NextState();
	}
}

// the player's record on the mini leaderboard's play list, or zeros without one
void cMatchMakingMenu::UpdateLeaderboardCache()
{
	const int record = Leaderboards_GetMyRecordNumber(m_board);
	if (record != -1)
	{
		m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Rank] = static_cast<int>(Leaderboards_GetRank(m_board, record));
		m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Score] = static_cast<int>(Leaderboards_GetScoreMatchmaking(m_board, record));
		m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Played] = static_cast<int>(Leaderboards_GetPlayed(m_board, record));
		m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_TopThree] = static_cast<int>(Leaderboards_GetTop3(m_board, record));
		m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Wins] = static_cast<int>(Leaderboards_GetWins(m_board, record));
		return;
	}
	m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Rank] = 0;
	m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Score] = 0;
	m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Played] = 0;
	m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_TopThree] = 0;
	m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Wins] = 0;
}

void cMatchMakingMenu::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	SceneManager* const scenes = ToolSceneManager();
	scenes->KillScene(Hash("MATCHMAKING_PLAYLIST_SELECT"));
}

// on to the lobby, or back (or after a lost connection) to the main menu
void cMatchMakingMenu::Finish()
{
	if (m_back == 0 && m_toMainMenu == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
}

void cMatchMakingMenu::OverrideInfo()
{
	if (!PartyManager::IsNetworkAvailableForMaster(false))
	{
		sprintf_s(m_pRank->m_pBuffer, 5, "-");
		ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\RANK"), m_pRank);
	}

	sprintf_s(m_pTopThree->m_pBuffer, 0x1E, "%d", g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_TopThree]);
	ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\TOP_3_NUMBER"), m_pTopThree);

	sprintf_s(m_pWins->m_pBuffer, 0x1E, "%d", g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_Wins]);
	ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\WINS"), m_pWins);

	sprintf_s(m_pGamesPlayed->m_pBuffer, 0x1E, "%d", g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_Played]);
	ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\GAMES_PLAYED"), m_pGamesPlayed);

	const int wins = g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_Wins];
	sprintf_s(m_pRatio->m_pBuffer, 0x1E, "%d/%d", wins, g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_Played] - wins);
	ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\RATIO"), m_pRatio);
}

// a play list's record read from the leaderboard goes into a profile without a score (the score
// rounded down to 100000, 1000 * 100000 below 100 million)
void cMatchMakingMenu::StoreLeaderboardStats()
{
	const unsigned int list = cMiniLeaderboard::m_uLeaderboardID;
	if (m_cache[list][kCache_Rank] == 0)
	{
		return;
	}
	if (g_ASNProfile->m_matchmakingStats[list][kStat_Score] == 0)
	{
		g_ASNProfile->m_matchmakingStats[list][kStat_Rank] = m_cache[list][kCache_Rank];
		unsigned int score = static_cast<unsigned int>(m_cache[list][kCache_Score]);
		if (score >= 1000000000)
		{
			score /= 1000000;
		}
		else if (score >= 100000000)
		{
			score /= 100000;
		}
		else
		{
			score = 1000;
		}
		g_ASNProfile->m_matchmakingStats[list][kStat_Score] = static_cast<int>(score * 100000);
		g_ASNProfile->m_matchmakingStats[list][kStat_Played] = m_cache[list][kCache_Played];
		g_ASNProfile->m_matchmakingStats[list][kStat_Wins] = m_cache[list][kCache_Wins];
		g_ASNProfile->m_matchmakingStats[list][kStat_TopThree] = m_cache[list][kCache_TopThree];
	}
	OverrideInfo();
}

// the selected play list's rating (the profile's score scaled down; 1000 without one)
void cMatchMakingMenu::UpdateScreenRank()
{
	unsigned int score = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[m_uiSelectedPos][kStat_Score]);
	bool shown = false;
	if (score >= 1000000000)
	{
		score /= 1000000;
		shown = true;
	}
	else if (score >= 0x5F5E100)
	{
		score /= 100000;
		shown = true;
	}
	if (shown && score != 0 && score != 0xFFFFFFFF)
	{
		sprintf_s(m_pRankNumber->m_pBuffer, 0x1E, "%d", score);
	}
	else
	{
		sprintf_s(m_pRankNumber->m_pBuffer, 0x1E, "1000");
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\RANK"), m_pRankNumber);
}

// moves the selection (2 / 4 up / down, 8 / 0x10 left / right, wrapping within the row; 0 shows
// it), plays the highlight's move and every option's state, then the help text and the details
void cMatchMakingMenu::Navigate(unsigned int move)
{
	switch (move)
	{
	case ::cFrontEndManager::Button_Up:
	case ::cFrontEndManager::Button_Down:
		m_uiSelectedPos = m_uiSelectedPos <= 2 ? m_uiSelectedPos + 3 : m_uiSelectedPos - 3;
		break;
	case ::cFrontEndManager::Button_Left:
		if (m_uiSelectedPos == 0)
		{
			m_uiSelectedPos = 2;
		}
		else if (m_uiSelectedPos == 3)
		{
			m_uiSelectedPos = 5;
		}
		else
		{
			m_uiSelectedPos -= 1;
		}
		break;
	case ::cFrontEndManager::Button_Right:
		if (m_uiSelectedPos == 2)
		{
			m_uiSelectedPos = 0;
		}
		else if (m_uiSelectedPos == 5)
		{
			m_uiSelectedPos = 3;
		}
		else
		{
			m_uiSelectedPos += 1;
		}
		break;
	}
	char object[50];
	sprintf_s(object, 0x32, "POS_%d", m_uiSelectedPos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_POS"), Hash(object), Hash(object), PLAYBACK_LINEAR, true);
	// the highlight animation of a direction, played on an object
	if (move == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (move)
		{
		case ::cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}
	for (unsigned int option = 0; option < 6; ++option)
	{
		sprintf_s(object, 0x32, "MATCHMAKING_PLAYLIST_SELECT\\OPTION_%d", option + 1);
		if (move == 0)
		{
			if (option == m_uiSelectedPos)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedPos)
		{
			switch (move)
			{
			case ::cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		}
	}
	if (move != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_cMatchMakingMenu_HelpTexts[m_uiSelectedPos], Hash("MENUSCENE"));
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		OverrideInfo();
		UpdateScreenRank();
	}
}

// without a cached rank the leaderboard is read again, otherwise the rank is shown
void cMatchMakingMenu::RefreshRank()
{
	if (m_cache[cMiniLeaderboard::m_uLeaderboardID][kCache_Rank] == -1)
	{
		m_boardState = cMatchMakingMenuBoardState_Start;
		return;
	}
	UpdateScreenRank();
}

// the leaderboard read: started (or skipped when the mini leaderboard refreshes it), then its
// result cached and stored
void cMatchMakingMenu::LeaderboardUpdate()
{
	switch (m_boardState)
	{
	case cMatchMakingMenuBoardState_Start:
		m_boardState = cMiniLeaderboard::m_bStartRefresh ? cMatchMakingMenuBoardState_Done : cMatchMakingMenuBoardState_Reading;
		break;
	case cMatchMakingMenuBoardState_Reading:
	{
		const int result = Leaderboards_UpdateRead(LeaderboardMode_Matchmaking, static_cast<int>(cMiniLeaderboard::m_uLeaderboardID),
			m_board);
		if (result == 1)
		{
			UpdateLeaderboardCache();
			StoreLeaderboardStats();
			UpdateScreenRank();
			m_boardState = cMatchMakingMenuBoardState_Done;
			return;
		}
		if (result == -1)
		{
			m_boardState = cMatchMakingMenuBoardState_Failed;
			if (m_readStarted != 0)
			{
				m_boardsDone = 1;
			}
		}
		break;
	}
	}
}

// the scene comes on with the play lists (only the first row), the record and the rank; once on:
// the mini leaderboard and, for a play list left unfinished, the penalty (one more game played
// and the rating lowered by 10000000, written to the leaderboard)
void cMatchMakingMenu::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_GP_Battle_Online, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		::cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		header->SetDetails(Hash("MENUSCENE"), Hash("MATCHMAKING"), Hash("SUBHEADER_MATCHMAKINGMENU"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->CreateScene(Hash("MATCHMAKING_PLAYLIST_SELECT"), true, 0);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(Hash("MATCHMAKING_PLAYLIST_SELECT\\OPTION_4"), true);
		ToolSceneManager()->HideObject(Hash("MATCHMAKING_PLAYLIST_SELECT\\OPTION_5"), true);
		ToolSceneManager()->HideObject(Hash("MATCHMAKING_PLAYLIST_SELECT\\OPTION_6"), true);
		ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\TITLE_1"), Hash("RACE"));
		ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\TITLE_2"), Hash("PLAYLIST_9"));
		ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\TITLE_3"), Hash("PLAYLIST_10"));
		sprintf_s(m_pRankNumber->m_pBuffer, 0x1E, "-");
		ToolSceneManager()->ChangeTextObjectString(Hash("MATCHMAKING_PLAYLIST_SELECT\\RANK"), m_pRankNumber);
		char object[50];
		sprintf_s(object, 0x32, "POS_%d", m_uiSelectedPos + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_POS"), Hash(object), Hash(object), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
		for (unsigned int option = 0; option < 6; ++option)
		{
			sprintf_s(object, 0x32, "MATCHMAKING_PLAYLIST_SELECT\\OPTION_%d", option + 1);
			if (option == m_uiSelectedPos)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
		}
		OverrideInfo();
		UpdateScreenRank();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("MATCHMAKING_PLAYLIST_SELECT\\NORMAL_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, 3, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		::cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
		mouse->m_pListener = this;
		mouse->Start();
		::cTouchMenuHelper* const touch = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->Start();
		::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		bar->SetText(Hash("MENUSCENE"), g_cMatchMakingMenu_HelpTexts[m_uiSelectedPos], true, 3, false, "{A}", Hash("SELECT"), "{B}",
			Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		return;
	}
	if (ToolSceneManager()->IsObjectAnimFinished(Hash("MATCHMAKING_PLAYLIST_SELECT\\MAINGROUP")) == 0)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
	::cMiniLeaderboard* const leaderboard = new (kMemAlloc) ::cMiniLeaderboard();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMiniLeaderboard", leaderboard, 0x4B);
	::cMiniLeaderboard::SetCallingScreen("cMatchMakingMenu");
	if (::cMiniLeaderboard::SetLeaderboard(LeaderboardMode_Matchmaking, m_uiSelectedPos, true))
	{
		RefreshRank();
	}
	if (!cMiniLeaderboard::m_bOn)
	{
		cMiniLeaderboard::m_bShow = true;
	}
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0 && user->GetMatchmakingPlayedFlag() != 0)
	{
		user->ClearMatchmakingPlayedFlags();
		int list;
		switch (static_cast<char>(user->GetMatchmakingPlayedFlag()))
		{
		case ' ':
			list = 0;
			break;
		case '!':
			list = 1;
			break;
		case '"':
			list = 2;
			break;
		default:
			NextState();
			return;
		}
		unsigned int score = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[list][kStat_Score]);
		if (score >= 1000000000)
		{
			score = (score / 1000000) * 100000;
		}
		if (score > 100000000)
		{
			score -= 10000000;
			if (score <= 100000000)
			{
				score = 100000000;
			}
		}
		m_writing = 1;
		SumoNet::NetBoards::UserData userData;
		memset(&userData, 0, sizeof(userData));
		g_ASNProfile->m_matchmakingStats[list][kStat_Played] += 1;
		userData.m_values[2] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[list][kStat_Played]);
		userData.m_values[3] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[list][kStat_Wins]);
		userData.m_values[4] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[list][kStat_TopThree]);
		const int started = Leaderboards_StartWrite(kMatchmakingBoard, list, score, &userData);
		m_writing = started != -1;
		if (started != -1)
		{
			g_ASNProfile->m_matchmakingStats[list][kStat_Score] = static_cast<int>(score);
		}
		UpdateScreenRank();
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kPENALTYPOPUP"), 0, 0, -1, 0, 0, -1, 0);
	}
	NextState();
}

// a touched play list: the selected one confirms, another is stepped onto
void cMatchMakingMenu::TouchMenu_AreaPressed(unsigned int area)
{
	if (m_state != kSceneState_Update || area >= 6)
	{
		return;
	}
	if (area == m_uiSelectedPos)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	// move the highlight to the touched cell by stepping onto it from a neighbour
	// (2 up, 4 down, 8 left, 0x10 right)
	const unsigned int selected = m_uiSelectedPos;
	if (area / 3 == selected / 3)
	{
		if (selected < area)
		{
			m_uiSelectedPos = area - 1;
			Navigate(::cFrontEndManager::Button_Right);
			return;
		}
		m_uiSelectedPos = area + 1;
		Navigate(::cFrontEndManager::Button_Left);
		return;
	}
	if (selected % 3 == area % 3)
	{
		if (selected < area)
		{
			m_uiSelectedPos = area - 3;
			Navigate(::cFrontEndManager::Button_Down);
			return;
		}
		m_uiSelectedPos = area + 3;
		Navigate(::cFrontEndManager::Button_Up);
		return;
	}
	if (selected % 3 < area % 3)
	{
		m_uiSelectedPos = area - 1;
		Navigate(::cFrontEndManager::Button_Right);
		return;
	}
	m_uiSelectedPos = area + 1;
	Navigate(::cFrontEndManager::Button_Left);
}

// the pointer over one of the shown play lists steps the selection onto it (IMouseMenu slot 6)
void cMatchMakingMenu::MouseMenu_AreaRollOver(unsigned int area)
{
	if (area >= 3 || area == m_uiSelectedPos)
	{
		return;
	}
	const unsigned int selected = m_uiSelectedPos;
	if (area / 3 == selected / 3)
	{
		const unsigned int direction = selected < area ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left;
		m_uiSelectedPos = selected < area ? area - 1 : area + 1;
		Navigate(direction);
		return;
	}
	if (selected % 3 == area % 3)
	{
		const unsigned int direction = selected < area ? ::cFrontEndManager::Button_Down : ::cFrontEndManager::Button_Up;
		m_uiSelectedPos = selected < area ? area - 3 : area + 3;
		Navigate(direction);
		return;
	}
	const unsigned int direction = selected % 3 < area % 3 ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left;
	m_uiSelectedPos = selected % 3 < area % 3 ? area - 1 : area + 1;
	Navigate(direction);
}

// leaving: the bar, header and mini leaderboard go off, the friends refresh, the scene goes off
// at rest; then any leaderboard write finishes (saving the profile) and, with the network, the
// selected play list's leaderboard is read before the next scene
void cMatchMakingMenu::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		::cMiniLeaderboard::TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		platform->m_userManager.GetMasterUser()->m_friendList.Repopulate();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		char object[50];
		sprintf_s(object, 0x32, "POS_%d", m_uiSelectedPos + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_POS"), Hash(object), Hash(object), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MATCHMAKING_PLAYLIST_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
		for (unsigned int option = 0; option < 6; ++option)
		{
			sprintf_s(object, 0x32, "MATCHMAKING_PLAYLIST_SELECT\\OPTION_%d", option + 1);
			if (option == m_uiSelectedPos)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
		}
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished() && cMiniLeaderboard::m_bHasTriggeredOff)
	{
		const unsigned int group = Hash("MATCHMAKING_PLAYLIST_SELECT\\MAINGROUP");
		if (ToolSceneManager()->IsObjectAnimFinished(group) != 0)
		{
			m_postUpdateStep = kPostStep_Writing;
		}
	}
	if (PartyManager::IsNetworkAvailableForMaster(false))
	{
		LeaderboardUpdate();
	}
	if (m_postUpdateStep != kPostStep_Writing)
	{
		return;
	}
	if (PartyManager::IsNetworkAvailableForMaster(false) && m_writing != 0)
	{
		const int result = Leaderboards_UpdateWrite();
		if (result == 1 || result == -1)
		{
			m_writing = 0;
			m_boardState = cMatchMakingMenuBoardState_Start;
			g_ASNProfile->OnSave();
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		}
		return;
	}
	if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state != SeMemoryCardManager::kState_Idle)
	{
		return;
	}
	if (m_boardsDone == 0 && m_boardState == cMatchMakingMenuBoardState_Done)
	{
		if (m_cache[m_uiSelectedPos][kCache_Score] == 0 && m_readStarted == 0)
		{
			::cMiniLeaderboard::SetLeaderboard(LeaderboardMode_Matchmaking, m_uiSelectedPos, false);
			const int started = Leaderboards_StartRead(LeaderboardMode_Matchmaking, static_cast<int>(m_uiSelectedPos),
				m_board);
			m_boardState = started == -1 ? cMatchMakingMenuBoardState_Failed : cMatchMakingMenuBoardState_Reading;
			if (m_boardState == cMatchMakingMenuBoardState_Failed)
			{
				m_boardsDone = 1;
			}
			m_readStarted = 1;
		}
		else
		{
			m_boardsDone = 1;
		}
	}
	if (!PartyManager::IsNetworkAvailableForMaster(false) ||
		(m_boardsDone != 0 && !cMiniLeaderboard::m_bReading &&
			(m_boardState == cMatchMakingMenuBoardState_Done || m_boardState == cMatchMakingMenuBoardState_Failed)))
	{
		NextState();
	}
}

// a lost connection opens its popup (once); confirm (the play list's announcer shout), left /
// right, back, the licence; any leaderboard write finishes (saving the profile), the leaderboard
// read goes on and the mini leaderboard follows the selection
void cMatchMakingMenu::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	if (m_updateStep != kStep_PopUp)
	{
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		SumoUser* const user = platform->m_userManager.GetMasterUser();
		if (user->IsOnline() == 0)
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), cMatchMakingMenu_OnNetworkLostClosed, this,
				-1, 0, 0, -1, 0);
			m_updateStep = kStep_PopUp;
			return;
		}
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		cLobby::m_MatchMakingPlayList = FeGameDatabaseHelpers::GetAllMatchMakingEvents(m_uiSelectedPos);
		switch (m_uiSelectedPos)
		{
		case 0:
			Announcer::PlayAnnouncerShout(HASH_Playlist_Race, 0, 0, 2000);
			break;
		case 1:
			Announcer::PlayAnnouncerShout(HASH_Playlist_Arena, 0, 0, 2000);
			break;
		case 2:
			Announcer::PlayAnnouncerShout(HASH_Playlist_LuckyDip, 0, 0, 2000);
			break;
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		Navigate(::cFrontEndManager::Button_Right);
	}
	else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		// (and Navigate(::cFrontEndManager::Button_Left))
		Navigate(::cFrontEndManager::Button_Left);
	}
	else if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_back = 1;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new (kMemAlloc) ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
	}
	if (PartyManager::IsNetworkAvailableForMaster(false) && m_writing != 0)
	{
		const int result = Leaderboards_UpdateWrite();
		if (result == 1)
		{
			m_writing = 0;
			m_boardState = cMatchMakingMenuBoardState_Start;
			g_ASNProfile->OnSave();
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		}
		else if (result == -1)
		{
			m_writing = 0;
			m_boardState = cMatchMakingMenuBoardState_Start;
			g_ASNProfile->OnSave();
			SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		}
	}
	if (PartyManager::IsNetworkAvailableForMaster(false))
	{
		LeaderboardUpdate();
	}
	if (::cMiniLeaderboard::SetLeaderboard(LeaderboardMode_Matchmaking, m_uiSelectedPos, true))
	{
		// (RefreshRank inline)
		RefreshRank();
	}
}
