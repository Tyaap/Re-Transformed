// The full leaderboard screen (FRIENDSMENU) behind the mini leaderboard: ten rows of the board chosen with SetLeaderboard
// (m_uLeaderboardMode 3 = a grand prix's times, 4 = a track's time attack times, 5 = matchmaking; m_uLeaderboardID the
// board), paged ten at a time, with {Y} cycling the filter: 0 the top of the board, 1 around the player, 2 the player's
// friends. The "around the player" filter is skipped when the player has no record on the board, the friends filter when
// the user has no friends (or the last read found none).
// Members (names are guesses): go back, the subtitle text, then five tables of ten CSizedStringGen* (positions, gamer
// tags, wins, losses, times / ratings), the row object prefix ("GP_", "TIME_" or ""), the score column's object name, the
// board's size, the highlighted row (1 based, 0 none), the filter shown, the filter {Y} switches to, a read in flight, the
// lost connection popup posted, the size of the friends board (-1 not read), the mouse menu helper, the touch menu helper,
// the area list, and the single-touch tracker.
// The two embedded helpers are built by the constructors the headers call: cTouchMenuHelper::cTouchMenuHelper (used here
// for the mouse helper) and cMouseMenuHelper::cMouseMenuHelper (the touch helper); the names of those two constructors
// look swapped, and the code below calls them in the same way.
#include "cFriendsMenu.h"

#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cButtonBar.h"
#include "cTouchMenuHelper.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cASNProfile.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"

#include <float.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "Libraries/Race/Source/GameConfig.h"

#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/Frontend/cTimeAttackSelect.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

bool cFriendsMenu::m_bTriggeredFriends;                                     // cFriendsMenu::m_bTriggeredFriends

unsigned int cFriendsMenu::m_uLeaderboardMode;                              // 0x00BE03A4
unsigned int cFriendsMenu::m_uLeaderboardID;                                // 0x00BE03A8
// by mode: "LEADERBOARD_RACE", "LEADERBOARD_BATTLE", "LEADERBOARD_LUCKYDIP" (the matchmaking
// boards' names), then the subtitle text objects of modes 3..5
extern const char* g_LeaderboardNames[6] = {
	"LEADERBOARD_RACE", "LEADERBOARD_BATTLE", "LEADERBOARD_LUCKYDIP", "FRIENDSMENU\\GP_MAINSUB_TITLE_TEXT",
	"FRIENDSMENU\\TIME_MAINSUB_TITLE_TEXT", "FRIENDSMENU\\MAINSUB_TITLE_TEXT"
};                             // 0x00B7CD90
extern const char* g_LeaderboardSubtitles[3] = { "LEADERBOARD_SUBTITLE_TOP", "LEADERBOARD_SUBTITLE_ME", "LEADERBOARD_SUBTITLE_FRIENDS" };                         // 0x00B7CDA8  "LEADERBOARD_SUBTITLE_TOP", ..._ME, ..._FRIENDS
extern const char* g_LeaderboardOnlineSubtitles[3] = { "LEADERBOARD_SUBTITLE_TOP", "LEADERBOARD_SUBTITLE_ME", "LEADERBOARD_SUBTITLE_FRIENDS_ONLINE" }; // 0x00B7CDB4  ..._TOP, ..._ME, ..._FRIENDS_ONLINE
extern const char* g_LeaderboardToggles[3] = { "TOGGLE_TOP", "TOGGLE_MY_POS", "TOGGLE_FRIENDS" };                           // 0x00B7CDC0  "TOGGLE_TOP", "TOGGLE_MY_POS", "TOGGLE_FRIENDS"

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the next filter's leaderboard read started, waiting for it (back to the start for an empty filter), the scene created and its parts on, waiting for them.
	enum
	{
		kPreStep_Read = 0,
		kPreStep_Reading = 1,
		kPreStep_Create = 10,
		kPreStep_Opening = 11
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kRows = 10;
	const unsigned int kTextSize = 0x32;
	const unsigned int kSubtitleSize = 100;
	const int kMirrorBoardOffset = 0x15;

	enum
	{
		kFilter_Top = 0,
		kFilter_Mine = 1,
		kFilter_Friends = 2,
		kNumFilters = 3
	};
}

// slides the highlight one row towards 'row' (the rows of the three lists move as one)
void cFriendsMenu::ChangeSelection(unsigned int row)
{
	char end[32];
	char start[32];
	const unsigned int selection = m_selection;
	if (row == selection)
	{
		return;
	}
	const unsigned int from = row > selection ? row - 1 : row + 1;
	sprintf_s(start, 0x20, "%d_TO_%d_ANIM_START", from, row);
	sprintf_s(end, 0x20, "%d_TO_%d_ANIM_END", from, row);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("FRIENDSMENU\\FRIENDSLIST"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("FRIENDSMENU\\GP_LIST"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("FRIENDSMENU\\TIME_LIST"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
	m_selection = row;
}

void cFriendsMenu::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int off = Hash("OFF");
		const unsigned int on = Hash("ON");
		scenes->PlayObjectAnimByHash(Hash("FRIENDSMENU\\MAINGROUP"), on, off, PLAYBACK_LINEAR, true);
		m_touchHelper.Stop(false);
		m_areas.ResetAreaStates();
		m_mouseHelper.Stop();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("FRIENDSMENU\\MAINGROUP")))
		{
			NextState();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOnOld();
		}
	}
}

void cFriendsMenu::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	ToolSceneManager()->KillScene(Hash("FRIENDSMENU"));
	m_bTriggeredFriends = false;
}

void cFriendsMenu::Finish()
{
	m_bTriggeredFriends = false;
}

// puts the highlight on a sensible row after a read: the player's own record for "around the
// player", else the first row, clamped to the rows read
void cFriendsMenu::SetCursor()
{
	char keyframe[64];
	if (m_selection == 0)
	{
		if (Leaderboards_GetNumRecords(m_filter) > 0)
		{
			if (m_filter == kFilter_Mine)
			{
				m_selection = static_cast<unsigned int>(Leaderboards_GetMyRecordNumber(kFilter_Mine) + 1);
			}
			else
			{
				m_selection = 1;
			}
		}
	}
	else if (m_selection > static_cast<unsigned int>(Leaderboards_GetNumRecords(m_filter)) && Leaderboards_GetNumRecords(m_filter) != 0)
	{
		m_selection = static_cast<unsigned int>(Leaderboards_GetNumRecords(m_filter));
	}
	if (m_selection != 0 && m_selection <= kRows)
	{
		if (m_selection == kRows)
		{
			sprintf_s(keyframe, 0x40, "9_TO_10_ANIM_END");
		}
		else
		{
			sprintf_s(keyframe, 0x40, "%d_TO_%d_ANIM_START", m_selection, m_selection + 1);
		}
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\GP_LIST"), Hash(keyframe), true);
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\TIME_LIST"), Hash(keyframe), true);
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\FRIENDSLIST"), Hash(keyframe), true);
		return;
	}
	if (Leaderboards_GetTableSize(m_filter) == 0)
	{
		const unsigned int offFrame = Hash("ANIM_OFF_START");
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\GP_LIST"), offFrame, true);
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\TIME_LIST"), offFrame, true);
		ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\FRIENDSLIST"), offFrame, true);
	}
}

// blanks the rows from 'first' (0 based) to the last
void cFriendsMenu::ClearSlots(int first)
{
	char difficulty[64];
	char column[64];
	char gamertag[64];
	char losses[64];
	char icon[64];
	char wins[64];
	char position[64];
	char ghost[64];
	const char* const prefix = m_prefix;
	const char* const columnName = m_column;
	for (int row = first; row < static_cast<int>(kRows); ++row)
	{
		const int number = row + 1;
		sprintf_s(m_posTexts[row]->m_pBuffer, kTextSize, "%s", "");
		sprintf_s(position, 0x40, "FRIENDSMENU\\%sPOS_TEXT_%d", prefix, number);
		ToolSceneManager()->ChangeTextObjectString(Hash(position), m_posTexts[row]);
		sprintf_s(gamertag, 0x40, "FRIENDSMENU\\%sGAMERTAG_%d", prefix, number);
		ToolSceneManager()->ChangeTextObjectString(Hash(gamertag), m_posTexts[row]);
		sprintf_s(column, 0x40, "FRIENDSMENU\\%s%s_%d", prefix, columnName, number);
		ToolSceneManager()->ChangeTextObjectString(Hash(column), m_posTexts[row]);
		sprintf_s(icon, 0x40, "FRIENDSMENU\\%sP_R_PLAYER_ICON_%d", prefix, number);
		ToolSceneManager()->HideObject(Hash(icon), true);
		sprintf_s(difficulty, 0x40, "FRIENDSMENU\\%sDIFFICULTY_%d", prefix, number);
		ToolSceneManager()->ChangeTextObjectString(Hash(difficulty), m_posTexts[row]);
		sprintf_s(wins, 0x40, "FRIENDSMENU\\WINS_%d", number);
		ToolSceneManager()->ChangeTextObjectString(Hash(wins), m_posTexts[row]);
		sprintf_s(losses, 0x40, "FRIENDSMENU\\LOSSES_%d", number);
		ToolSceneManager()->ChangeTextObjectString(Hash(losses), m_posTexts[row]);
		sprintf_s(ghost, 0x40, "FRIENDSMENU\\GHOST_%d", number);
		ToolSceneManager()->HideObject(Hash(ghost), true);
	}
}

// fills the rows from the records read and moves the slider to the page's place in the board
void cFriendsMenu::OverrideInfo()
{
	char difficulty[64];
	char icon[64];
	char column[64];
	char position[64];
	char gamertag[68];
	const char* const prefix = m_prefix;
	const int count = Leaderboards_GetNumRecords(m_filter);
	for (int record = 0; record < count; ++record)
	{
		const int number = record + 1;
		sprintf_s(position, 0x40, "FRIENDSMENU\\%sPOS_TEXT_%d", prefix, number);
		sprintf_s(m_posTexts[record]->m_pBuffer, kTextSize, "%d", Leaderboards_GetRank(m_filter, record));
		ToolSceneManager()->ChangeTextObjectString(Hash(position), m_posTexts[record]);
		sprintf_s(gamertag, 0x40, "FRIENDSMENU\\%sGAMERTAG_%d", prefix, number);
		sprintf_s(m_gamertagTexts[record]->m_pBuffer, kTextSize, "%s", Leaderboards_GetName(m_filter, record));
		ToolSceneManager()->ChangeTextObjectString(Hash(gamertag), m_gamertagTexts[record]);
		sprintf_s(column, 0x40, "FRIENDSMENU\\%s%s_%d", prefix, m_column, number);
		CSizedStringGen* const score = m_scoreTexts[record];
		switch (m_uLeaderboardMode)
		{
		case LeaderboardMode_GrandPrix:
		{
			const float time = static_cast<float>(static_cast<double>(static_cast<__int64>(Leaderboards_GetScoreGrandPrix(m_filter, record))) / 1000.0f);
			sprintf_s(score->m_pBuffer, kTextSize, "%s", CreateStringFromTimeMS(time, false, false));
			ToolSceneManager()->ChangeTextObjectString(Hash(column), score);
			const unsigned int character = Leaderboards_GetCharacter(m_filter, record);
			sprintf_s(icon, 0x40, "FRIENDSMENU\\%sP_R_PLAYER_ICON_%d", prefix, number);
			ToolSceneManager()->SetNewTexture(Hash(icon),
				character == 0 ? Hash("HalfUnlocked_Normal.tga") : GameDatabase::GetRacerFromNetworkID(static_cast<int>(character) - 1)->m_charSelectIconHash,
				Hash("MENUSCENE"));
			ToolSceneManager()->ShowObject(Hash(icon), true);
			sprintf_s(difficulty, 0x40, "FRIENDSMENU\\%sDIFFICULTY_%d", prefix, number);
			const char* level = 0;
			switch (Leaderboards_GetDifficulty(m_filter, record))
			{
			case ::kClass_C:
				level = "GP_EASY";
				break;
			case ::kClass_B:
				level = "GP_MEDIUM";
				break;
			case ::kClass_A:
				level = "GP_HARD";
				break;
			case ::kClass_AllStar:
				level = "GP_EXPERT";
				break;
			}
			if (level != 0)
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int text = Hash(level);
				scenes->ChangeTextObjectString(Hash(difficulty), text);
			}
			break;
		}
		case LeaderboardMode_TimeAttack:
		{
			const float time = static_cast<float>(static_cast<double>(static_cast<__int64>(Leaderboards_GetScore(m_filter, record))) / 1000.0f);
			sprintf_s(score->m_pBuffer, kTextSize, "%s", CreateStringFromTimeMS(time, false, true));
			const unsigned int character = Leaderboards_GetCharacter(m_filter, record);
			sprintf_s(difficulty, 0x40, "FRIENDSMENU\\%sP_R_PLAYER_ICON_%d", prefix, number);
			ToolSceneManager()->SetNewTexture(Hash(difficulty),
				character == 0 ? Hash("HalfUnlocked_Normal.tga") : GameDatabase::GetRacerFromNetworkID(static_cast<int>(character) - 1)->m_charSelectIconHash,
				Hash("MENUSCENE"));
			ToolSceneManager()->ShowObject(Hash(difficulty), true);
			sprintf_s(icon, 0x40, "FRIENDSMENU\\GHOST_%d", number);
			if (Leaderboards_HasAttachment(m_filter, record))
			{
				const unsigned int on = Hash("ON");
				const unsigned int start = Hash("ON");
				const unsigned int from = Hash("ON");
				SceneManager* const playScenes = ToolSceneManager();
				playScenes->PlayObjectAnimByHash(Hash(icon), from, start, on, PLAYBACK_LINEAR, -1, true);
				ToolSceneManager()->ShowObject(Hash(icon), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(icon), true);
			}
			break;
		}
		case LeaderboardMode_Matchmaking:
			sprintf_s(score->m_pBuffer, kTextSize, "%lld", Leaderboards_GetScoreMatchmaking(m_filter, record));
			sprintf_s(icon, 0x40, "FRIENDSMENU\\WINS_%d", number);
			sprintf_s(m_winsTexts[record]->m_pBuffer, kTextSize, "%d", Leaderboards_GetWins(m_filter, record));
			ToolSceneManager()->ChangeTextObjectString(Hash(icon), m_winsTexts[record]);
			sprintf_s(difficulty, 0x40, "FRIENDSMENU\\LOSSES_%d", number);
			const unsigned int played = Leaderboards_GetPlayed(m_filter, record);
			sprintf_s(m_lossesTexts[record]->m_pBuffer, kTextSize, "%d", played - Leaderboards_GetWins(m_filter, record));
			ToolSceneManager()->ChangeTextObjectString(Hash(difficulty), m_lossesTexts[record]);
			break;
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(column), score);
	}
	ClearSlots(count);
	const int size = Leaderboards_GetTableSize(m_filter);
	const int start = Leaderboards_GetStartIndex(m_filter);
	if (size != 0)
	{
		float place;
		if (start == 0)
		{
			place = 0.0f;
		}
		else if (start + count == size)
		{
			place = 1.0f;
		}
		else
		{
			place = static_cast<float>(start) / static_cast<float>(size);
		}
		SceneManager* const sceneManager = ToolSceneManager();
		sceneManager->SetObjectKeyframeByHash(Hash("FRIENDSMENU\\SLIDERBOX"), Hash("ANIM_START"), Hash("ANIM_END"), place, true);
	}
}

void cFriendsMenu::PageUp()
{
	if (Leaderboards_GetStartIndex(m_filter) > 0)
	{
		m_reading = Leaderboards_StartReadPrevious(m_filter) != 0xFFFFFFFF;
	}
}

void cFriendsMenu::PageDown()
{
	const int start = Leaderboards_GetStartIndex(m_filter);
	const int count = Leaderboards_GetNumRecords(m_filter);
	if (start + count < Leaderboards_GetTableSize(m_filter))
	{
		m_reading = Leaderboards_StartReadNext(m_filter) != 0xFFFFFFFF;
	}
}

// {B} back, and {Y} with the filter it switches to (when there is another)
void cFriendsMenu::SetNextFilterButton()
{
	const int next = m_nextFilter;
	if (m_filter == next)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("FRIENDSMENU"), 0, true, 1, false, "{B}", Hash("BACK"), 0);
		return;
	}
	::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	const unsigned int toggle = Hash(g_LeaderboardToggles[next]);
	bar->SetText(Hash("FRIENDSMENU"), 0, true, 2, false, "{B}", Hash("BACK"), "{Y}", toggle, 0);
}

// the name hash of the track whose (1 based) board number is 'board' + 1, mirror boards taken as the
// normal ones
int cFriendsMenu::GetGPNameHash(int board)
{
	const int track = board >= 0x15 ? board - kMirrorBoardOffset : board;   // a new value (0x0074ED49 add eax, -0x15)
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		const TrackInfo* const info = GameDatabase::GetTrackFromIndex(i);
		if (info->m_networkId == track + 1)
		{
			return static_cast<int>(Hash(info->m_pSumoToolRefString));
		}
	}
	return 0;
}

void cFriendsMenu::SetLeaderboard(unsigned int mode, unsigned int board)
{
	m_uLeaderboardMode = mode;
	m_uLeaderboardID = board;
}

cFriendsMenu::~cFriendsMenu()
{
	for (unsigned int row = 0; row < kRows; ++row)
	{
		delete m_scoreTexts[row];
		delete m_lossesTexts[row];
		delete m_winsTexts[row];
		delete m_gamertagTexts[row];
		delete m_posTexts[row];
	}
	delete m_pSubtitle;
	// then the members: the area list, the touch helper and the mouse helper
}

// the network-lost popup's close callback: leave the screen
void cFriendsMenu_OnNetworkLostClosed(void* data, int)                 // 0x0074EED0
{
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
	::cFriendsMenu* const menu = static_cast<::cFriendsMenu*>(data);
	menu->m_goBack = 1;
	menu->NextState();
}

// the low byte is the row (or the page arrow), the next the kind: 0 a row, 1 the arrows
void cFriendsMenu::TouchMenu_AreaPressed(unsigned int id)
{
	const int index = id & 0xFF;
	if ((id >> 8) == 0)
	{
		if (static_cast<unsigned int>(index) <= static_cast<unsigned int>(Leaderboards_GetNumRecords(m_filter)) && index != m_selection)
		{
			ChangeSelection(index);
		}
	}
	else if ((id >> 8) == 1)
	{
		switch (index)
		{
		case 0:
		{
			PageUp();
			break;
		}
		case 1:
		{
			PageDown();
			break;
		}
		}
	}
}

cFriendsMenu::cFriendsMenu()
{
	m_goBack = 0;
	cFriendsMenu::m_bTriggeredFriends = true;
	m_pSubtitle = new CSizedStringGen(kSubtitleSize);
	for (unsigned int row = 0; row < kRows; ++row)
	{
		m_posTexts[row] = new CSizedStringGen(kTextSize);
		m_gamertagTexts[row] = new CSizedStringGen(kTextSize);
		m_winsTexts[row] = new CSizedStringGen(kTextSize);
		m_lossesTexts[row] = new CSizedStringGen(kTextSize);
		m_scoreTexts[row] = new CSizedStringGen(kTextSize);
	}
	m_prefix[0] = 0;
	m_unknown12C = 0;
	m_tableSize = 0;
	m_selection = 0;
	m_filter = kFilter_Top;
	m_nextFilter = kFilter_Top;
	m_reading = false;
	m_lostShown = false;
	m_friendsSize = -1;
}

// the hash of the 'index'th grand prix (its first word)
int cFriendsMenu::GetGPHash(int index)
{
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	return gps[index]->m_nameHash;
}

// the hash of the track on the (0 based) board, mirror boards folded onto the normal ones
int cFriendsMenu::GetTrackHash(int board)
{
	const int track = board >= 0x15 ? board - kMirrorBoardOffset : board;   // a new value (0x0074ED49 add eax, -0x15)
	const ::std::vector<TrackInfo* > tracks = FeGameDatabaseHelpers::GetAllTracks();
	return tracks[track]->m_nameHash;
}

// remembers the player's rank on a time attack board in the profile
void cFriendsMenu::UpdateProfileRank()
{
	if (m_uLeaderboardMode != LeaderboardMode_TimeAttack)
	{
		return;
	}
	const int mine = Leaderboards_GetMyRecordNumber(m_filter);
	if (mine < 0 || g_ASNProfile == 0)
	{
		return;
	}
	const unsigned int track = static_cast<unsigned int>(GetTrackHash(static_cast<int>(m_uLeaderboardID)));
	const bool mirrored = m_uLeaderboardID >= 0x15;
	unsigned int stored = 0xFFFFFFFF;
	g_ASNProfile->ReadGhostLeaderboardRank(track, stored, mirrored);
	const unsigned int rank = Leaderboards_GetRank(m_filter, mine);
	if (rank != stored)
	{
		g_ASNProfile->WriteGhostLeaderboardRank(track, rank, mirrored);
	}
}

// picks the filter {Y} switches to: the next one, skipping "around the player" without a record
// of the player's and "friends" without friends
void cFriendsMenu::SetNextFilter()
{
	m_nextFilter = m_filter + 1;
	if (m_nextFilter == kFilter_Mine)
	{
		switch (m_uLeaderboardMode)
		{
		case LeaderboardMode_GrandPrix:
		{
			if (FeGameDatabaseHelpers::GetGpBestTimeByIndex(m_uLeaderboardID) == FLT_MAX)
			{
				++m_nextFilter;
			}
			break;
		}
		case LeaderboardMode_TimeAttack:
		{
			if (g_ASNProfile != 0)
			{
				const unsigned int track = static_cast<unsigned int>(GetTrackHash(static_cast<int>(m_uLeaderboardID)));
				unsigned int rank = 0xFFFFFFFF;
				g_ASNProfile->ReadGhostLeaderboardRank(track, rank, m_uLeaderboardID >= 0x15);
				if (rank == 0xFFFFFFFF)
				{
					++m_nextFilter;
				}
			}
			break;
		}
		case LeaderboardMode_Matchmaking:
		{
			const int rating = g_ASNProfile->m_matchmakingStats[m_uLeaderboardID][::cASNProfile::kOnlineStats_Rating];
			if (rating == -1 || rating == 0)
			{
				m_nextFilter = kFilter_Friends;
			}
			break;
		}
		}
	}
	if (m_nextFilter == kFilter_Friends)
	{
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		const SumoFriendList& friends = platform->m_userManager.GetMasterUser()->m_friendList;
		if (friends.m_refreshing != 0
			|| friends.m_friends.size() <= 0
			|| m_friendsSize == 0)
		{
			++m_nextFilter;
		}
	}
	if (m_nextFilter >= kNumFilters)
	{
		m_nextFilter = kFilter_Top;
	}
}

// "<board name> - <filter>" under the title
void cFriendsMenu::SetSubtitle()
{
	char subtitle[256];
	switch (m_uLeaderboardMode)
	{
	case LeaderboardMode_GrandPrix:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int text = static_cast<unsigned int>(GetGPHash(static_cast<int>(m_uLeaderboardID)));
		strcpy_s(subtitle, 0x100, scenes->GetTextString(Hash("ALT_TRACK_SELECT"), text));
		break;
	}
	case LeaderboardMode_TimeAttack:
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int text = static_cast<unsigned int>(GetGPNameHash(static_cast<int>(m_uLeaderboardID)));
		strcpy_s(subtitle, 0x100, scenes->GetTextString(Hash("BUTTON_BAR"), text));
		break;
	}
	case LeaderboardMode_Matchmaking:
	{
		// the board's own name is shown elsewhere; only the filter
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int text = Hash(g_LeaderboardOnlineSubtitles[m_filter]);
		scenes->ChangeTextObjectString(Hash(g_LeaderboardNames[m_uLeaderboardMode]), text);
		return;
	}
	default:
	{
		subtitle[0] = 0;
		break;
	}
	}
	strcat_s(subtitle, 0x100, " - ");
	SceneManager* const scenes = ToolSceneManager();
	const unsigned int filterText = Hash(g_LeaderboardSubtitles[m_filter]);
	strcat_s(subtitle, 0x100, scenes->GetTextString(Hash("FRIENDSMENU"), filterText));
	strcpy_s(m_pSubtitle->m_pBuffer, kSubtitleSize, subtitle);
	ToolSceneManager()->ChangeTextObjectString(Hash(g_LeaderboardNames[m_uLeaderboardMode]), m_pSubtitle);
}

// switches to the filter {Y} offers and starts reading it; false when there is no other
bool cFriendsMenu::ChangeFilter()
{
	m_filter = m_nextFilter;
	SetNextFilter();
	if (m_filter == m_nextFilter)
	{
		return false;
	}
	SetNextFilterButton();
	SetSubtitle();
	if (m_filter == kFilter_Friends)
	{
		m_friendsSize = -1;
	}
	m_reading = Leaderboards_StartRead(m_uLeaderboardMode, m_uLeaderboardID, m_filter) != -1;
	if (m_filter == kFilter_Mine)
	{
		m_selection = 0;
	}
	return true;
}

// 0 start the first read, 1 wait for it, 10 build the screen, 11 wait for it to come on
void cFriendsMenu::PreUpdate()
{
	const int step = m_preUpdateStep;
	if (step == kPreStep_Read)
	{
		SetNextFilter();
		const int filter = m_nextFilter;
		m_filter = filter;
		if (filter == kFilter_Friends)
		{
			m_friendsSize = -1;
		}
		Leaderboards_StartRead(m_uLeaderboardMode, m_uLeaderboardID, filter);
		m_preUpdateStep = kPreStep_Reading;
		return;
	}
	if (step == kPreStep_Reading)
	{
		const int read = Leaderboards_UpdateRead(m_uLeaderboardMode, m_uLeaderboardID, m_filter);
		if (read == 1)
		{
			const int size = Leaderboards_GetTableSize(m_filter);
			m_tableSize = size;
			if (m_filter == kFilter_Friends)
			{
				m_friendsSize = size;
				if (size == 0)
				{
					// no friends on the board: start again without that filter
					m_preUpdateStep = kPreStep_Read;
					return;
				}
			}
			UpdateProfileRank();
			m_preUpdateStep = kPreStep_Create;
		}
		else if (read == -1)
		{
			m_preUpdateStep = kPreStep_Create;
			return;
		}
		if (!PartyManager::IsNetworkAvailableForMaster(false))
		{
			m_preUpdateStep = kPreStep_Create;
		}
		return;
	}
	if (step == kPreStep_Create)
	{
		// the manager fetched ahead of the arguments each time (0x0074F8E6 / 0x0074F911)
		{
			SceneManager* const scenes = ToolSceneManager();
			scenes->CreateScene(Hash("FRIENDSMENU"), true, 0);
		}
		{
			SceneManager* const scenes = ToolSceneManager();
			scenes->PlayObjectAnimByHash(Hash("FRIENDSMENU\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		SetSubtitle();
		switch (m_uLeaderboardMode)
		{
		case LeaderboardMode_GrandPrix:
		{
			sprintf_s(m_prefix, 0x20, "GP_");
			sprintf_s(m_column, 0x20, "TIME");
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\GRAND_PRIX"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_ATTACK"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\FRIENDSLIST"), true);
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\GP_HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\HEADER_GROUP"), true);
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\GP_MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_MAINSUB_TITLE_TEXT"), true);
			break;
		}
		case LeaderboardMode_TimeAttack:
		{
			sprintf_s(m_prefix, 0x20, "TIME_");
			sprintf_s(m_column, 0x20, "TIME_COUNTER");
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\TIME_ATTACK"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GRAND_PRIX"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\FRIENDSLIST"), true);
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\TIME_HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GP_HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\HEADER_GROUP"), true);
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\TIME_MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GP_MAINSUB_TITLE_TEXT"), true);
			break;
		}
		case LeaderboardMode_Matchmaking:
		{
			sprintf_s(m_prefix, 0x20, "");
			sprintf_s(m_column, 0x20, "RANK");
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\FRIENDSLIST"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GRAND_PRIX"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_ATTACK"), true);
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GP_HEADER_GROUP"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_HEADER_GROUP"), true);
			::GetSceneManager()->ChangeTextObjectString(Hash("FRIENDSMENU\\ONLINEFRIENDS_TEXT"), Hash(g_LeaderboardNames[m_uLeaderboardID]));
			::GetSceneManager()->ShowObject(Hash("FRIENDSMENU\\MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\GP_MAINSUB_TITLE_TEXT"), true);
			::GetSceneManager()->HideObject(Hash("FRIENDSMENU\\TIME_MAINSUB_TITLE_TEXT"), true);
			break;
		}
		}
		SetCursor();
		OverrideInfo();

		::cTouchAreaList* const areas = &m_areas;
		areas->Clear();
		areas->AddAreas(const_cast<char*>("FRIENDSMENU\\POS_BOX_%d"), 1, 1,
			::cTouchMenuArea::AreaType_Touch, 10, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("FRIENDSMENU\\MAIN_BOX"), 0x102, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("FRIENDSMENU\\POINTER_SCROLL_DOWN"), 0x101, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("FRIENDSMENU\\POINTER_SCROLL_UP"), 0x100, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_mouseHelper.m_pListener = this;
		m_mouseHelper.m_pAreas = areas;
		m_mouseHelper.SetDefaultMouse();
		::cTouchMenuHelper* const touch = &m_touchHelper;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->m_pAreas = areas;
		touch->m_pTracker = &m_tracker;
		{
			::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			bar->SetText(Hash("FRIENDSMENU"), 0, false, 1, true, "{B}", Hash("BACK"), 0);
		}
		SetNextFilter();
		SetNextFilterButton();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, areas);
		touch->Start();
		m_preUpdateStep = kPreStep_Opening;
	}
	else if (step == kPreStep_Opening)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("FRIENDSMENU\\MAINGROUP")) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			NextState();
		}
	}
}

void cFriendsMenu::Update()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(::cFrontEndManager::kNetMode_Lobby, true) != ::cFrontEndManager::kNetFlow_Continue)
	{
		NextState();
		return;
	}
	if (!m_bTriggeredFriends)
	{
		NextState();
		return;
	}
	m_mouseHelper.Update(0);
	m_touchHelper.Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (!PartyManager::IsNetworkAvailableForMaster(false) && !m_lostShown)
	{
		PopUpManager* const popups = PopUpManager::ms_pSE_RTTI_SINGLETON;
		popups->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), cFriendsMenu_OnNetworkLostClosed, this, -1, 0, 0, -1, 0);
		m_lostShown = true;
	}
	if (buttons & ::cFrontEndManager::Button_Cancel)
	{
		PlaySound(kSound_Back, OutputRouting_Main);
		m_goBack = 1;
		NextState();
	}
	if (!m_reading)
	{
		unsigned int row = m_selection;
		if ((buttons & ::cFrontEndManager::Button_Up) && row != 0)
		{
			if (row > 1)
			{
				--row;
			}
			else
			{
				PageUp();
			}
			const unsigned int on = Hash("HIGHLIGHT_ON");
			const unsigned int off = Hash("HIGHLIGHT_OFF");
			const unsigned int from = Hash("HIGHLIGHT_OFF");
			const unsigned int arrow = Hash("FRIENDSMENU\\TOPARROW");
			SceneManager* const playScenes = GetSceneManager();
			playScenes->PlayObjectAnimByHash(arrow, from, off, on, PLAYBACK_LINEAR, -1, true);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		if ((buttons & ::cFrontEndManager::Button_Down) && m_selection != 0)
		{
			unsigned int last = static_cast<unsigned int>(Leaderboards_GetNumRecords(m_filter));
			if (last < kRows)
			{
				last = static_cast<unsigned int>(Leaderboards_GetNumRecords(m_filter));
			}
			else
			{
				last = kRows;
			}
			if (m_selection < last)
			{
				++row;
			}
			else if (m_selection == kRows)
			{
				PageDown();
			}
			const unsigned int on = Hash("HIGHLIGHT_ON");
			const unsigned int off = Hash("HIGHLIGHT_OFF");
			const unsigned int from = Hash("HIGHLIGHT_OFF");
			const unsigned int arrow = Hash("FRIENDSMENU\\BOTARROW");
			SceneManager* const playScenes = GetSceneManager();
			playScenes->PlayObjectAnimByHash(arrow, from, off, on, PLAYBACK_LINEAR, 1, true);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		if (row != m_selection)
		{
			ChangeSelection(row);
		}
		if ((buttons & ::cFrontEndManager::Button_Left) && m_selection != 0)
		{
			PageUp();
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		if ((buttons & ::cFrontEndManager::Button_Right) && m_selection != 0)
		{
			PageDown();
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
		if ((buttons & ::cFrontEndManager::Button_Y) && ChangeFilter())
		{
			ClearSlots(0);
			const unsigned int offFrame = Hash("ANIM_OFF_START");
			ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\GP_LIST"), offFrame, true);
			ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\TIME_LIST"), offFrame, true);
			ToolSceneManager()->SetToKeyframe(Hash("FRIENDSMENU\\FRIENDSLIST"), offFrame, true);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
	}
	if (!m_reading)
	{
		return;
	}
	const int read = Leaderboards_UpdateRead(m_uLeaderboardMode, m_uLeaderboardID, m_filter);
	if (read == 1)
	{
		SetCursor();
		UpdateProfileRank();
		OverrideInfo();
		m_reading = false;
	}
	else if (read == -1)
	{
		m_reading = false;
		SetCursor();
		OverrideInfo();
	}
}
