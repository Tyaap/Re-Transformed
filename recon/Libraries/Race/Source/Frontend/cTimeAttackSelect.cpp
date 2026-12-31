// The time attack selection: the trophy grid (ALT_GP_SELECT, ten grand prix and the DLC cell), then the
// chosen grand prix's four tracks (ALT_TRACK_SELECT) with the island in 3D, and beside them the online
// leaderboard of the highlighted track (five rows: the records around the player, the staff ghost to beat
// and the player's own best). The statics m_uiSelectedTA / m_uiSelectedTATrack hold the highlighted
// cells. Update step: 0 the grid, 1 switching to the tracks, 2 waiting for the transition, 3 the tracks,
// 4 back to the grid, 5 waiting.
// Members (names are guesses): go back, the group whose animation ends the screen, idle time, five
// CSizedStringGen texts each for the rows' gamer tag, time, rank and split, the leaderboard state machine
// (1 start read, 2 reading, 3 / 4 fetching the ghost of the record to race, 5 next ghost, 6 done, 7 / 8
// page back, 9 failed), fifty 0x320-byte board caches (record count, own record, ten names of 0x32, ranks,
// scores, characters, "has ghost" bytes, online ids), the highlighted board, the board being read, the list
// read (0 top, 1 around the player, 2 friends), the record whose ghost is wanted, ghosts still to fetch, a
// flag that the staff ghosts are all beaten, pages left to read back, and the track whose island is shown.
// The spectre (ghost) slot the hot lap game type races against (0xB4 bytes: time, character, rank, ghost
// data, ..., name) and the friends' times (ten records of a float and an 0x80-byte name); both are named
// here by guess.
#include "cTimeAttackSelect.h"
#include "GPEventInfo.h"
#include "TimeAttackBoardCache.h"
#include "SumoNetOnlineId.h"
#include "HotLapGhostData.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "cCharacterSelectMulti.h"
#include "cCareerMenu.h"
#include "cMiniLeaderboard.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "cLicence.h"
#include "cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cButtonBar.h"
#include "cHeaderHelper.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "cMouseMenuHelper.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SlCore/Common/MemAllocNew.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "cGrandPrixSelect.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: the chosen board's read finished, its ghost attachment
	// fetched, its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Board = 0,
		kPostStep_Attachment = 1,
		kPostStep_Close = 2,
		kPostStep_Closing = 3
	};

	const unsigned int kNumCaches = 50;
	const unsigned int kRows = 5;
	const unsigned int kTextSize = 50;

	// the records kept per board cache
	const int kMaxCachedRecords = 10;

	enum
	{
		kStep_Grid = 0,
		kStep_ToTracks = 1,
		kStep_TracksTransition = 2,
		kStep_Tracks = 3,
		kStep_ToGrid = 4,
		kStep_GridTransition = 5
	};

	enum
	{
		kBoard_StartRead = 1,
		kBoard_Reading = 2,
		kBoard_PickGhost = 3,
		kBoard_ReadingGhost = 4,
		kBoard_NextGhost = 5,
		kBoard_Done = 6,
		kBoard_PageBack = 7,
		kBoard_ReadingPage = 8,
		kBoard_Failed = 9
	};

	const unsigned int kGhostDataSize = 12288;

	const int kMirrorBoardOffset = 21;
}

TimeAttackBoardCache cTimeAttackSelect::m_SelectedLeaderboardCache;  // 0x00C52D60  a copy of the chosen board's cache

unsigned int cTimeAttackSelect::m_uiSelectedTA;  // 0x00C52D58
unsigned int cTimeAttackSelect::m_uiSelectedTATrack;  // 0x00C52D5C
HotLapSpectre g_online_spectre_data[1];  // 0x00C53080  the ghost the hot lap races
unsigned int TimeAttackHelpHashes[2] =
{
	Hash("HIGHLIGHT_TIMEATTACK_OFFLINE"),
	Hash("HIGHLIGHT_TIMEATTACK_ONLINE")
};  // 0x00C53704  offline, online

// whether a grand prix's track (or its mirrored version) is unlocked
bool cTimeAttackSelect::IsTrackSelectable(unsigned int gp, unsigned int track)
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const cup = gps[gp];
	const unsigned int index = track;
	if (cup->m_events[index].m_track == Hash("seasidehill"))
	{
		cup->m_events[index].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	TrackInfo* const record = GameDatabase::GetTrack(cup->m_events[index].m_track);
	if (record != 0 && (cup->m_events[index].m_mirrored ? record->m_mirrorUnlocked : record->m_unlocked))
	{
		return true;
	}
	return false;
}

cTimeAttackSelect::cTimeAttackSelect()
{
	m_idleTime = 0.0f;
	m_goBack = 0;
	for (unsigned int row = 0; row < kRows; ++row)
	{
		m_gamertagTexts[row] = new CSizedStringGen(kTextSize);
		m_timeTexts[row] = new CSizedStringGen(kTextSize);
		m_rankTexts[row] = new CSizedStringGen(kTextSize);
		m_splitTexts[row] = new CSizedStringGen(kTextSize);
	}
	m_selectedBoard = 0;
	m_readBoard = 0;
	m_list = 1;
	m_boardState = 0;
	memset(m_caches, 0, sizeof(m_caches));
	memset(&cTimeAttackSelect::m_SelectedLeaderboardCache, 0, sizeof(cTimeAttackSelect::m_SelectedLeaderboardCache));
	for (unsigned int board = 0; board < kNumCaches; ++board)
	{
		m_caches[board].m_count = -1;
	}
	m_pShownTrack = 0;
	m_staffBeaten = 0;
}

cTimeAttackSelect::~cTimeAttackSelect()
{
	for (unsigned int row = 0; row < kRows; ++row)
	{
		delete m_splitTexts[row];
		delete m_rankTexts[row];
		delete m_timeTexts[row];
		delete m_gamertagTexts[row];
	}
}

// copies the records just read (at most ten) into the board's cache
void cTimeAttackSelect::UpdateLeaderboardCache()
{
	int count = Leaderboards_GetNumRecords(m_list);
	const int mine = Leaderboards_GetMyRecordNumber(m_list);
	if (count >= kMaxCachedRecords)
	{
		count = kMaxCachedRecords;
	}
	else if (count <= -1)
	{
		return;
	}
	m_caches[m_readBoard].m_count = count;
	m_caches[m_readBoard].m_playerRow = mine;
	for (int record = 0; record < count; ++record)
	{
		strcpy_s(m_caches[m_readBoard].m_names[record], kTextSize, Leaderboards_GetName(m_list, record));
		m_caches[m_readBoard].m_ranks[record] = Leaderboards_GetRank(m_list, record);
		m_caches[m_readBoard].m_scores[record] = static_cast<unsigned int>(Leaderboards_GetScore(m_list, record));
		m_caches[m_readBoard].m_characters[record] = Leaderboards_GetCharacter(m_list, record);
		m_caches[m_readBoard].m_hasGhost[record] = Leaderboards_HasAttachment(m_list, record);
		const SumoNet::NetOnlineId* const id = Leaderboards_GetOnlineId(m_list, record);
		unsigned int* const copy = m_caches[m_readBoard].m_onlineIds[record];
		copy[0] = id->m_words[0];
		copy[1] = id->m_words[1];
		copy[2] = id->m_words[2];
		copy[3] = id->m_words[3];
	}
}

// the friends ahead of the player (all of them when the player has no record)
void cTimeAttackSelect::PopulateFriendTimesList()
{
	for (int i = 0; i < 10; ++i)
	{
		g_online_friend_times[i].m_time = 0.0f;
		memset(g_online_friend_times[i].m_name, 0, sizeof(g_online_friend_times[i].m_name));
	}
	// the list is read from the member for each call
	const int count = Leaderboards_GetNumRecords(m_list);
	if (count <= 0)
	{
		return;
	}
	int ahead = Leaderboards_GetMyRecordNumber(m_list);
	if (ahead == -1)
	{
		ahead = count;
	}
	for (int record = 0; record < ahead; ++record)
	{
		g_online_friend_times[record].m_time = static_cast<float>(Leaderboards_GetScore(m_list, record)) / 1000.0f;
		strcpy_s(g_online_friend_times[record].m_name, 128, Leaderboards_GetName(m_list, record));
	}
}

// reads the friends' times of the highlighted board
void cTimeAttackSelect::GetLeaderboardFriendTimes()
{
	m_boardState = kBoard_StartRead;
	m_readBoard = m_selectedBoard;
	m_list = 2;
}

// fills the hot lap spectre slot from the cached record (the next one when it is the record
// asked for)
void cTimeAttackSelect::SetupSpectreMetaData(int record)
{
	int index = m_ghostRecord;
	if (index == record)
	{
		++index;
	}
	HotLapSpectre* const spectre = g_online_spectre_data;
	if (spectre->m_pData != 0)
	{
		delete[] static_cast<char*>(spectre->m_pData);
		spectre->m_pData = 0;
	}
	if (index < 0)
	{
		// not in the original, which read record -1: the player leads the board, so there is no ghost ahead
		spectre->m_time = 0.0f;
		spectre->m_character = 0;
		spectre->m_rank = 0;
		spectre->m_racer = 0;
		memset(spectre->m_name, 0, sizeof(spectre->m_name));
		memset(spectre->m_reserved, 0, sizeof(spectre->m_reserved));
		return;
	}
	const unsigned int score = (m_caches[m_selectedBoard].m_count != 0 && m_caches[m_selectedBoard].m_count != -1) ? m_caches[m_selectedBoard].m_scores[index] : 0;
	spectre->m_time = static_cast<float>(score) / 1000.0f;
	spectre->m_character = (m_caches[m_selectedBoard].m_count != 0 && m_caches[m_selectedBoard].m_count != -1) ? m_caches[m_selectedBoard].m_characters[index] : 0;
	spectre->m_rank = (m_caches[m_selectedBoard].m_count != 0 && m_caches[m_selectedBoard].m_count != -1) ? m_caches[m_selectedBoard].m_ranks[index] : 0;
	spectre->m_racer = 0;
	strcpy_s(spectre->m_name, 128, Leaderboards_GetName(m_list, index));
	for (unsigned int i = 0; i < 8; ++i)
	{
		spectre->m_reserved[i] = 0;
	}
}

// keeps a copy of the ghost just read; not in the original: one too large for the block is left out (the race then
// has no ghost), one from an earlier choice is freed, and the rest of the block is cleared
void cTimeAttackSelect::SetupGhost()
{
	const void* const source = Leaderboards_GetAttachmentPtr();
	const unsigned int size = Leaderboards_GetAttachmentSize();
	delete[] static_cast<char*>(g_online_spectre_data[m_ghostsLeft].m_pData);
	g_online_spectre_data[m_ghostsLeft].m_pData = 0;
	if (source == 0 || size > kGhostDataSize)
	{
		return;
	}
	char* const data = new char[kGhostDataSize];
	memcpy(data, source, size);
	memset(data + size, 0, kGhostDataSize - size);
	g_online_spectre_data[m_ghostsLeft].m_pData = data;
}

void cTimeAttackSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
	ToolSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}

// on to the character selection, or back to the career menu
void cTimeAttackSelect::Finish()
{
	if (m_goBack == 0)
	{
		cCharacterSelectMulti* const scene = new cCharacterSelectMulti();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCharacterSelectMulti", scene, 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 0;
	cCareerMenu* const scene = new cCareerMenu();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCareerMenu", scene, 3);
}

void cTimeAttackSelect::HideAllTrackStuff()
{
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\PARTYPLAY_INFO"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TIME_ATTACK_OFFLINE"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_5"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_6"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_7"), true);
	ToolSceneManager()->HideObject(Hash("ALT_TRACK_SELECT\\TRACK_OPTION_8"), true);
}

// empties the five leaderboard rows of one scene
void cTimeAttackSelect::ClearSlots(bool gpScene)
{
	const char* const prefix = gpScene ? "ALT_GP_SELECT\\" : "ALT_TRACK_SELECT\\";
	char gamertag[64];
	char time[64];
	char split[64];
	char rank[64];
	char picture[64];
	char arrow[64];
	for (unsigned int row = 0; row < kRows; ++row)
	{
		const unsigned int number = row + 1;
		sprintf_s(gamertag, sizeof(gamertag), "%sGAMERTAG_%s_%d", prefix, "ON", number);
		sprintf_s(m_gamertagTexts[row]->m_pBuffer, kTextSize, "");
		ToolSceneManager()->ChangeTextObjectString(Hash(gamertag), m_gamertagTexts[row]);
		sprintf_s(time, sizeof(time), "%sTIME_%s_%d", prefix, "ON", number);
		sprintf_s(m_timeTexts[row]->m_pBuffer, kTextSize, "--:--:---");
		ToolSceneManager()->ChangeTextObjectString(Hash(time), m_timeTexts[row]);
		sprintf_s(split, sizeof(split), "%sSPLIT_TIME_%s_%d", prefix, "ON", number);
		sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "--:---");
		ToolSceneManager()->ChangeTextObjectString(Hash(split), m_splitTexts[row]);
		sprintf_s(rank, sizeof(rank), "%sRANK_%s_%d", prefix, "ON", number);
		sprintf_s(m_rankTexts[row]->m_pBuffer, kTextSize, "-----");
		ToolSceneManager()->ChangeTextObjectString(Hash(rank), m_rankTexts[row]);
		sprintf_s(picture, sizeof(picture), "%sCHAR_PIC_%s_%d", prefix, "ON", number);
		ToolSceneManager()->SetNewTexture(Hash(picture), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
		sprintf_s(arrow, 50, "%sARROW_%s_%d_STATE", prefix, "ON", number);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(arrow), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
	}
}

// picks the record whose ghost the hot lap races (the one just ahead of the player, or the last
// one) and starts fetching it; with no records the screen just leaves
void cTimeAttackSelect::GetLeaderboardAttachment()
{
	const int count = m_caches[m_selectedBoard].m_count;
	if (count != -1 && count > 0)
	{
		const int mine = m_caches[m_selectedBoard].m_playerRow;
		m_ghostRecord = 0;
		m_ghostRecord = (mine != -1 ? mine : count) - 1;
		SetupSpectreMetaData(mine);
		m_ghostsLeft = 0;
		m_pagesBack = 1;
		m_boardState = kBoard_PickGhost;
		return;
	}
	m_postUpdateStep = kPostStep_Close;
}

// stores the player's new rank on the highlighted track in the profile
void cTimeAttackSelect::UpdateProfileRank()
{
	const int mine = Leaderboards_GetMyRecordNumber(m_list);
	if (mine < 0 || g_ASNProfile == 0)
	{
		return;
	}
	bool mirrored = false;
	const TrackInfo* track;
	if (m_uiSelectedTA == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		unsigned int index = tracks.size() - 1;
		if (m_uiSelectedTATrack < index)
		{
			index = m_uiSelectedTATrack;
		}
		mirrored = (m_uiSelectedTATrack & 1) != 0;
		track = tracks[index >> 1];
	}
	else
	{
		GPInfo* const cup = FeGameDatabaseHelpers::GetAllGPs()[m_uiSelectedTA];
		mirrored = cup->m_events[m_uiSelectedTATrack].m_mirrored;
		track = GameDatabase::GetTrack(cup->m_events[m_uiSelectedTATrack].m_track);
	}
	const unsigned int hash = track->m_nameHash;
	unsigned int stored = 0xFFFFFFFF;
	g_ASNProfile->ReadGhostLeaderboardRank(hash, stored, mirrored);
	const unsigned int rank = Leaderboards_GetRank(m_list, mine);
	if (rank != stored)
	{
		g_ASNProfile->WriteGhostLeaderboardRank(hash, rank, mirrored);
	}
}

// fills the four track cells of the highlighted grand prix: names, icons, locks, notifications
// and medals
void cTimeAttackSelect::OverrideTrackTextures(bool gpScene)
{
	const char* const titleFormat = gpScene ? "ALT_GP_SELECT\\TRACK_TITLE_TEXT_%d" : "ALT_TRACK_SELECT\\TRACK_TITLE_TEXT_%d";
	const char* const iconFormat = gpScene ? "ALT_GP_SELECT\\TRACK_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_ICON_%d";
	const char* const firstFormat = gpScene ? "ALT_GP_SELECT\\TRACK_FIRST_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_FIRST_ICON_%d";
	const char* const medalFormat = gpScene ? "ALT_GP_SELECT\\TRACK_PROGRESS_ICON_%d" : "ALT_TRACK_SELECT\\TRACK_PROGRESS_ICON_%d";
	char name[50];
	const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
	if (m_uiSelectedTA == kDlcGP)
	{
		const unsigned int cells = tracks.size() * 2;
		for (unsigned int cell = 1; cell <= kTracksPerGP; ++cell)
		{
			if (cell - 1 >= cells)
			{
				sprintf_s(name, sizeof(name), gpScene ? "ALT_GP_SELECT\\TRACK_OPTION_%d" : "ALT_TRACK_SELECT\\TRACK_OPTION_%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
				continue;
			}
			TrackInfo* const track = tracks[(cell - 1) >> 1];
			const bool mirrored = ((cell - 1) & 1) != 0;
			sprintf_s(name, sizeof(name), titleFormat, cell);
			ToolSceneManager()->ChangeTextObjectString(Hash(name), Hash(track->m_pSumoToolRefString), Hash("BUTTON_BAR"));
			sprintf_s(name, sizeof(name), iconFormat, cell);
			ToolSceneManager()->SetNewTexture(Hash(name), mirrored ? track->m_dLCTrackImageMirrorHash : track->m_trackImageHash);
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
			ToolSceneManager()->HideObject(Hash(name), true);
			// (the DLC cells only look at the normal version's staff flag)
			sprintf_s(name, sizeof(name), firstFormat, cell);
			if (track->m_staffGhostsBeaten != 0)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_Maxed.tga"));
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			else if (mirrored ? track->m_mirrorUnlocked != 0 && track->m_mirrorNew != 0 : track->m_unlocked != 0 && track->m_new != 0)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(name), true);
			}
			sprintf_s(name, sizeof(name), medalFormat, cell);
			switch (mirrored ? track->m_staffGhostLevelMirrored : track->m_staffGhostLevel)
			{
			case 0:
				ToolSceneManager()->HideObject(Hash(name), true);
				break;
			case 1:
				ToolSceneManager()->ShowObject(Hash(name), true);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Bronze.tga"));
				break;
			case 2:
				ToolSceneManager()->ShowObject(Hash(name), true);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Silver.tga"));
				break;
			case 3:
				ToolSceneManager()->ShowObject(Hash(name), true);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Gold.tga"));
				break;
			case 4:
				ToolSceneManager()->ShowObject(Hash(name), true);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_AllStar.tga"));
				break;
			}
		}
		return;
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const cup = gps[m_uiSelectedTA];
	for (unsigned int cell = 1; cell <= kTracksPerGP; ++cell)
	{
		sprintf_s(name, sizeof(name), titleFormat, cell);
		ToolSceneManager()->ChangeTextObjectString(Hash(name),
			cup->m_events[cell - 1].m_trackNameHash, Hash("BUTTON_BAR"));
		sprintf_s(name, sizeof(name), iconFormat, cell);
		ToolSceneManager()->SetNewTexture(Hash(name), cup->m_events[cell - 1].m_trackImageHash);
		if (IsTrackSelectable(m_uiSelectedTA, cell - 1) == 0)
		{
			if (!gpScene)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Track_LockedGlass.tga"));
			}
			else
			{
				ToolSceneManager()->HideObject(Hash(name), true);
				sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
		}
		else if (gpScene)
		{
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION_%d_LOCKED", cell);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		if (static_cast<unsigned int>(cup->m_events[cell - 1].m_track) == Hash("seasidehill"))
		{
			cup->m_events[cell - 1].m_track = static_cast<int>(Hash("seasidehill2"));
		}
		TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[cell - 1].m_track));
		if (track == 0)
		{
			continue;
		}
		const bool mirrored = cup->m_events[cell - 1].m_mirrored;
		sprintf_s(name, sizeof(name), firstFormat, cell);
		if ((mirrored ? track->m_staffGhostsBeatenMirrored : track->m_staffGhostsBeaten) != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_Maxed.tga"));
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else if (mirrored ? track->m_mirrorUnlocked != 0 && track->m_mirrorNew != 0 : track->m_unlocked != 0 && track->m_new != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		sprintf_s(name, sizeof(name), medalFormat, cell);
		switch (mirrored ? track->m_staffGhostLevelMirrored : track->m_staffGhostLevel)
		{
		case 0:
			ToolSceneManager()->HideObject(Hash(name), true);
			break;
		case 1:
			ToolSceneManager()->ShowObject(Hash(name), true);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Bronze.tga"));
			break;
		case 2:
			ToolSceneManager()->ShowObject(Hash(name), true);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Silver.tga"));
			break;
		case 3:
			ToolSceneManager()->ShowObject(Hash(name), true);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_Gold.tga"));
			break;
		case 4:
			ToolSceneManager()->ShowObject(Hash(name), true);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Medal_TimeAtack_AllStar.tga"));
			break;
		}
	}
}

// the highlighted track's record
TrackInfo* cTimeAttackSelect::GetSelectedTrack()
{
	if (m_uiSelectedTA == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		// not in the original: a track has two cells (its mirrored version is the second), and the test of the index. The
		// original took the cell for the track, past the end from the last tracks' cells
		return (m_uiSelectedTATrack >> 1) < tracks.size() ? tracks[m_uiSelectedTATrack >> 1] : 0;
	}
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	GPInfo* const cup = gps[m_uiSelectedTA];
	const unsigned int index = m_uiSelectedTATrack;
	if (static_cast<unsigned int>(cup->m_events[index].m_track) == Hash("seasidehill"))
	{
		cup->m_events[index].m_track = static_cast<int>(Hash("seasidehill2"));
	}
	return GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[index].m_track));
}

// the highlighted track (or its mirrored version) is no longer new
void cTimeAttackSelect::SetTrackNewToFalse()
{
	if (m_uiSelectedTA != kDlcGP)
	{
		const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
		GPInfo* const cup = gps[m_uiSelectedTA];
		if (static_cast<unsigned int>(cup->m_events[m_uiSelectedTATrack].m_track) == Hash("seasidehill"))
		{
			cup->m_events[m_uiSelectedTATrack].m_track = static_cast<int>(Hash("seasidehill2"));
		}
		TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[m_uiSelectedTATrack].m_track));
		if (track != 0)
		{
			if (cup->m_events[m_uiSelectedTATrack].m_mirrored)
			{
				if (track->m_mirrorNew)
				{
					track->m_mirrorNew = false;
				}
			}
			else if (track->m_new)
			{
				track->m_new = false;
			}
		}
	}
	else
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		// not in the original: the test of the index
		TrackInfo* const track = (m_uiSelectedTATrack >> 1) < tracks.size() ? tracks[m_uiSelectedTATrack >> 1] : 0;
		if (track != 0)
		{
			if ((m_uiSelectedTATrack & 1) != 0)
			{
				if (track->m_mirrorNew)
				{
					track->m_mirrorNew = false;
				}
			}
			else if (track->m_new)
			{
				track->m_new = false;
			}
		}
	}
}

// the trophy grid's notifications
void cTimeAttackSelect::HideAllGpStuff()
{
	ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\PARTYPLAY_INFO"), true);
	ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\TIME_ATTACK_OFFLINE"), true);
	ToolSceneManager()->ShowObject(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), true);
	char name[50];
	if (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() == 0)
	{
		ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\OPTION11"), true);
	}
	else
	{
		ToolSceneManager()->ShowObject(Hash("ALT_GP_SELECT\\OPTION11"), true);
		const unsigned int count = FeGameDatabaseHelpers::GetAllUnlockedNewDLCTracks().size();
		if (count == 0)
		{
			ToolSceneManager()->HideObject(Hash("ALT_GP_SELECT\\FIRST_ICON11"), true);
		}
		else if (count == 1)
		{
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash("Notification_ExclamationMark.tga"));
		}
		else if (count <= 9)
		{
			sprintf_s(name, sizeof(name), "Notification_%d.tga", count);
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash(name));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash("ALT_GP_SELECT\\FIRST_ICON11"), Hash("Notification_9Plus.tga"));
		}
	}
	for (unsigned int gp = 0; gp < kNumGPs; ++gp)
	{
		sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\FIRST_ICON%d", gp + 1);
		if (FeGameDatabaseHelpers::IsGPUnlockedByIndex(gp) && FeGameDatabaseHelpers::IsGPNewByIndex(gp) != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		if (gp < 4)
		{
			sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\TRACK_PROGRESS_ICON_%d", gp + 1);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
	}
	OverrideTrackTextures(true);
}

// the leaderboard rows without a network: the four staff ghosts and the player's best (in the
// row the player's staff level puts it, or the first when every ghost is beaten)
void cTimeAttackSelect::OverrideInfoOffline(bool gpScene)
{
	const char* const prefix = gpScene ? "ALT_GP_SELECT\\" : "ALT_TRACK_SELECT\\";
	bool mirrored = false;
	const TrackInfo* track;
	if (m_uiSelectedTA == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		unsigned int index = tracks.size() - 1;
		if (m_uiSelectedTATrack < index)
		{
			index = m_uiSelectedTATrack;
		}
		mirrored = (m_uiSelectedTATrack & 1) != 0;
		track = tracks[index >> 1];
	}
	else
	{
		GPInfo* const cup = FeGameDatabaseHelpers::GetAllGPs()[m_uiSelectedTA];
		mirrored = cup->m_events[m_uiSelectedTATrack].m_mirrored;
		track = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[m_uiSelectedTATrack].m_track));
	}
	const unsigned int hash = track->m_nameHash;
	unsigned int staffLevel = 0;
	g_ASNProfile->ReadGhostStaffLevel(hash, &staffLevel, mirrored);
	float best = kNoBestTime;
	g_ASNProfile->GetGhostTime(hash, best, mirrored);
	unsigned int character = 0;
	g_ASNProfile->GetGhostCharacter(hash, character, mirrored);
	unsigned int characterPicture = 0;
	if (GameDatabase::GetRacer(character) != 0)  // (character != 0 in the original)
	{
		characterPicture = static_cast<unsigned int>(GameDatabase::GetRacer(character)->m_charSelectIconHash);
	}
	int playerRow = 4 - static_cast<int>(staffLevel);
	if ((mirrored ? track->m_staffGhostsBeatenMirrored : track->m_staffGhostsBeaten) != 0)
	{
		playerRow = 0;
	}
	int staff = 0;
	char name[50];
	char time[20];
	char split[64];
	for (unsigned int row = 0; row < kRows; ++row)
	{
		const unsigned int number = row + 1;
		sprintf_s(name, sizeof(name), "%sRANK_ON_%d", prefix, number);
		sprintf_s(m_rankTexts[row]->m_pBuffer, kTextSize, "%d", number);
		ToolSceneManager()->ChangeTextObjectString(Hash(name), m_rankTexts[row]);
		if (static_cast<int>(row) == playerRow)
		{
			sprintf_s(name, sizeof(name), "%sCHAR_PIC_ON_%d", prefix, number);
			if (character == 0)
			{
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
			}
			else
			{
				ToolSceneManager()->SetNewTexture(Hash(name), characterPicture, Hash("MENUSCENE"));
			}
			sprintf_s(name, sizeof(name), "%sTIME_ON_%d", prefix, number);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(best, time, 1);
			sprintf_s(m_timeTexts[row]->m_pBuffer, kTextSize, "%s", time);
			if (best == kNoBestTime)
			{
				sprintf_s(m_timeTexts[row]->m_pBuffer, kTextSize, "--:--:---");
			}
			ToolSceneManager()->ChangeTextObjectString(Hash(name), m_timeTexts[row]);
			sprintf_s(name, sizeof(name), "%sGAMERTAG_ON_%d", prefix, number);
			strcpy_s(m_gamertagTexts[row]->m_pBuffer, kTextSize, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
			ToolSceneManager()->ChangeTextObjectString(Hash(name), m_gamertagTexts[row]);
			sprintf_s(name, sizeof(name), "%sSPLIT_TIME_ON_%d", prefix, number);
			sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "");
			ToolSceneManager()->ChangeTextObjectString(Hash(name), m_splitTexts[row]);
			sprintf_s(name, sizeof(name), "%sARROW_ON_%d_STATE", prefix, number);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("USER"), Hash("USER"), PLAYBACK_LINEAR, true);
			continue;
		}
		// the staff ghosts from the expert down
		sprintf_s(name, sizeof(name), "%sCHAR_PIC_ON_%d", prefix, number);
		// (the normal version's character is looked up even when the mirrored one is shown)
		const RacerInfo* racer = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffChars[3 - staff]));
		if (mirrored)
		{
			racer = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffCharsMirrored[3 - staff]));
		}
		SceneManager* const scenes = ToolSceneManager();
		if (racer != 0)
		{
			scenes->SetNewTexture(Hash(name), racer->m_charSelectIconHash);
		}
		else
		{
			scenes->SetNewTexture(Hash(name), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
		}
		sprintf_s(name, sizeof(name), "%sTIME_ON_%d", prefix, number);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(track->m_staffGhostTimes[3 - staff], time, 1);
		if (mirrored)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(track->m_staffGhostTimesMirrored[3 - staff], time, 1);
		}
		sprintf_s(m_timeTexts[row]->m_pBuffer, kTextSize, "%s", time);
		ToolSceneManager()->ChangeTextObjectString(Hash(name), m_timeTexts[row]);
		// (the split always uses the normal version's staff time)
		sprintf_s(split, sizeof(split), "%sSPLIT_TIME_ON_%d", prefix, number);
		sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeOffsetMS(track->m_staffGhostTimes[3 - staff] - best));
		if (best == kNoBestTime)
		{
			sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(split), m_splitTexts[row]);
		sprintf_s(name, sizeof(name), "%sGAMERTAG_ON_%d", prefix, number);
		unsigned int title = Hash("STAFF_GHOST_EXPERT");
		switch (staff)
		{
		case 1:
			title = Hash("STAFF_GHOST_HARD");
			break;
		case 2:
			title = Hash("STAFF_GHOST_MEDIUM");
			break;
		case 3:
			title = Hash("STAFF_GHOST_EASY");
			break;
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(name), title, Hash("BUTTON_BAR"));
		sprintf_s(name, sizeof(name), "%sARROW_ON_%d_STATE", prefix, number);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
		++staff;
	}
}

// swings the 3D view from the island shown to the highlighted track's (forward or back)
void cTimeAttackSelect::AttachIslands(bool forward)
{
	TrackInfo* const track = GetSelectedTrack();
	if (track == 0 || m_pShownTrack == 0)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	const unsigned int from = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(m_pShownTrack->m_pDisplayName);
	const unsigned int to = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(track->m_pDisplayName);
	if (forward)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(from, to);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(to, from);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
	m_pShownTrack = track;
}

// the leaderboard rows with a network: the cached records around the player, the staff ghost
// to beat (unless every one is beaten) and the player's best
void cTimeAttackSelect::OverrideInfoMixed(bool gpScene)
{
	static const char* staffLevelHash[4] = { "STAFF_GHOST_EASY", "STAFF_GHOST_MEDIUM", "STAFF_GHOST_HARD", "STAFF_GHOST_EXPERT" };  // 0x00BA58B4
	const char* const prefix = gpScene ? "ALT_GP_SELECT\\" : "ALT_TRACK_SELECT\\";
	const TimeAttackBoardCache* const cache = &m_caches[m_selectedBoard];
	const int cached = cache->m_count;
	int count = cached != -1 ? cached : 0;
	const int mine = cached == -1 ? 0 : cache->m_playerRow;
	bool mirrored = false;
	const TrackInfo* track;
	if (m_uiSelectedTA == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		unsigned int index = tracks.size() - 1;
		if (m_uiSelectedTATrack < index)
		{
			index = m_uiSelectedTATrack;
		}
		mirrored = (m_uiSelectedTATrack & 1) != 0;
		track = tracks[index >> 1];
	}
	else
	{
		GPInfo* const cup = FeGameDatabaseHelpers::GetAllGPs()[m_uiSelectedTA];
		mirrored = cup->m_events[m_uiSelectedTATrack].m_mirrored;
		track = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[m_uiSelectedTATrack].m_track));
	}
	const unsigned int hash = track->m_nameHash;
	unsigned int staffLevel = 0;
	g_ASNProfile->ReadGhostStaffLevel(hash, &staffLevel, mirrored);
	float ghostTime = kNoBestTime;
	g_ASNProfile->GetGhostTime(hash, ghostTime, mirrored);
	unsigned int character = 0;
	g_ASNProfile->GetGhostCharacter(hash, character, mirrored);
	unsigned int characterPicture = 0;
	if (GameDatabase::GetRacer(character) != 0)  // (character != 0 in the original)
	{
		characterPicture = static_cast<unsigned int>(GameDatabase::GetRacer(character)->m_charSelectIconHash);
	}
	unsigned int profileRank = 0xFFFFFFFF;
	g_ASNProfile->ReadGhostLeaderboardRank(hash, profileRank, mirrored);
	int rows = 3;
	m_staffBeaten = (mirrored ? track->m_staffGhostsBeatenMirrored : track->m_staffGhostsBeaten);
	if (m_staffBeaten != 0)
	{
		rows = 4;
	}
	const float best = ghostTime < kNoBestTime ? ghostTime : kNoBestTime;
	ClearSlots(gpScene);
	if (count <= rows)
	{
		rows = count;
	}
	int first;
	if (mine < 0)
	{
		first = count - rows;
	}
	else
	{
		first = mine - rows;
		if (first < 0)
		{
			++rows;
			first = 0;
		}
	}
	char name[64];
	char time[64];
	char split[64];
	char rank[64];
	char picture[64];
	char arrow[64];
	for (int row = 0; row < rows; ++row)
	{
		const int number = row + 1;
		const int record = first + row;
		const bool valid = (cache->m_count != 0 && cache->m_count != -1);
		sprintf_s(name, sizeof(name), "%sGAMERTAG_ON_%d", prefix, number);
		sprintf_s(m_gamertagTexts[row]->m_pBuffer, kTextSize, "%s", valid ? cache->m_names[record] : 0);
		ToolSceneManager()->ChangeTextObjectString(Hash(name), m_gamertagTexts[row]);
		sprintf_s(time, sizeof(time), "%sTIME_ON_%d", prefix, number);
		const unsigned int score = valid ? cache->m_scores[record] : 0;
		const float seconds = static_cast<float>(score) / 1000.0f;
		sprintf_s(m_timeTexts[row]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeMS(seconds, false, true));
		ToolSceneManager()->ChangeTextObjectString(Hash(time), m_timeTexts[row]);
		sprintf_s(split, sizeof(split), "%sSPLIT_TIME_ON_%d", prefix, number);
		sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeOffsetMS(seconds - best));
		if (ghostTime == kNoBestTime)
		{
			sprintf_s(m_splitTexts[row]->m_pBuffer, kTextSize, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(split), m_splitTexts[row]);
		sprintf_s(rank, sizeof(rank), "%sRANK_ON_%d", prefix, number);
		sprintf_s(m_rankTexts[row]->m_pBuffer, kTextSize, "%d", valid ? cache->m_ranks[record] : 0);
		ToolSceneManager()->ChangeTextObjectString(Hash(rank), m_rankTexts[row]);
		const unsigned int networkCharacter = valid ? cache->m_characters[record] : 0;
		sprintf_s(picture, sizeof(picture), "%sCHAR_PIC_ON_%d", prefix, number);
		if (networkCharacter != 0 && GameDatabase::GetRacerFromNetworkID(networkCharacter - 1) != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(picture),
				static_cast<unsigned int>(GameDatabase::GetRacerFromNetworkID(networkCharacter - 1)->m_charSelectIconHash), Hash("MENUSCENE"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(picture), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
		}
		sprintf_s(arrow, 50, "%sARROW_ON_%d_STATE", prefix, number);
		const unsigned int state = Hash(record == mine ? "USER" : "ERMOTE");
		ToolSceneManager()->PlayObjectAnimByHash(Hash(arrow), state, state, PLAYBACK_LINEAR, true);
	}
	if (m_staffBeaten == 0)
	{
		// the fourth row: the staff ghost of the player's level
		sprintf_s(picture, 50, "%sCHAR_PIC_ON_%d", prefix, 4);
		const RacerInfo* racer = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffChars[staffLevel]));
		if (mirrored)
		{
			racer = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffCharsMirrored[staffLevel]));
		}
		if (racer == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(picture), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(picture), racer->m_charSelectIconHash);
		}
		sprintf_s(picture, 50, "%sTIME_ON_%d", prefix, 4);
		const float staffTime = (mirrored ? track->m_staffGhostTimesMirrored[staffLevel] : track->m_staffGhostTimes[staffLevel]);
		sprintf_s(m_timeTexts[3]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeMS(staffTime, false, true));
		ToolSceneManager()->ChangeTextObjectString(Hash(picture), m_timeTexts[3]);
		sprintf_s(picture, 50, "%sGAMERTAG_ON_%d", prefix, 4);
		sprintf_s(arrow, sizeof(arrow), "%sRANK_ON_%d", prefix, 4);
		sprintf_s(m_rankTexts[3]->m_pBuffer, kTextSize, "-");
		ToolSceneManager()->ChangeTextObjectString(Hash(arrow), m_rankTexts[3]);
		// (the split always uses the normal version's staff time)
		sprintf_s(rank, sizeof(rank), "%sSPLIT_TIME_ON_%d", prefix, 4);
		sprintf_s(m_splitTexts[3]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeOffsetMS(track->m_staffGhostTimes[staffLevel] - best));
		if (ghostTime == kNoBestTime)
		{
			sprintf_s(m_splitTexts[3]->m_pBuffer, kTextSize, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(rank), m_splitTexts[3]);
		ToolSceneManager()->ChangeTextObjectString(Hash(picture), Hash(staffLevelHash[staffLevel]), Hash("BUTTON_BAR"));
		sprintf_s(picture, 50, "%sARROW_ON_%d_STATE", prefix, 4);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(picture), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
	}
	if (mine > 3 || mine < 0 || mine == rows)
	{
		// the fifth row: the player's own best
		sprintf_s(picture, 50, "%sCHAR_PIC_ON_%d", prefix, 5);
		if (character == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(picture), Hash("HalfUnlocked_Normal.tga"), Hash("MENUSCENE"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(picture), characterPicture, Hash("MENUSCENE"));
		}
		sprintf_s(picture, 50, "%sTIME_ON_%d", prefix, 5);
		sprintf_s(m_timeTexts[4]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeMS(ghostTime, false, true));
		if (ghostTime == kNoBestTime)
		{
			sprintf_s(m_timeTexts[4]->m_pBuffer, kTextSize, "--:--:---");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(picture), m_timeTexts[4]);
		sprintf_s(picture, 50, "%sGAMERTAG_ON_%d", prefix, 5);
		strcpy_s(m_gamertagTexts[4]->m_pBuffer, kTextSize, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
		ToolSceneManager()->ChangeTextObjectString(Hash(picture), m_gamertagTexts[4]);
		sprintf_s(split, sizeof(split), "%sSPLIT_TIME_ON_%d", prefix, 5);
		sprintf_s(m_splitTexts[4]->m_pBuffer, kTextSize, "%s", CreateStringFromTimeOffsetMS(ghostTime - best));
		if (ghostTime == kNoBestTime)
		{
			sprintf_s(m_splitTexts[4]->m_pBuffer, kTextSize, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(split), m_splitTexts[4]);
		if (profileRank != 0xFFFFFFFF && profileRank != 0)
		{
			sprintf_s(rank, sizeof(rank), "%sRANK_ON_%d", prefix, 5);
			sprintf_s(m_rankTexts[4]->m_pBuffer, kTextSize, "%d", profileRank);
			ToolSceneManager()->ChangeTextObjectString(Hash(rank), m_rankTexts[4]);
		}
		sprintf_s(picture, 50, "%sARROW_ON_%d_STATE", prefix, 5);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(picture), Hash("USER"), Hash("USER"), PLAYBACK_LINEAR, true);
	}
}

// shows the highlighted track's island alone
void cTimeAttackSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	TrackInfo* const track = GetSelectedTrack();
	if (track == 0)
	{
		return;
	}
	const unsigned int asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByDisplayName(track->m_pDisplayName);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(asset, c3dManager::kNoAsset);
	m_pShownTrack = track;
}

// shows the cached board, or starts reading it
void cTimeAttackSelect::GetLeaderboard()
{
	if (m_caches[m_selectedBoard].m_count != -1)
	{
		OverrideInfoMixed(false);
		return;
	}
	if (PartyManager::IsNetworkAvailableForMaster(false))
	{
		m_readBoard = m_selectedBoard;
		m_boardState = kBoard_StartRead;
		m_list = 1;
		ClearSlots(true);
		ClearSlots(false);
	}
}

// the leaderboard state machine (see the file comment)
void cTimeAttackSelect::LeaderboardUpdate()
{
	const int filter = 4;
	switch (m_boardState)
	{
	case kBoard_StartRead:
	{
		const int result = Leaderboards_StartRead(filter, m_readBoard, m_list);
		if (result == -1)
		{
			m_boardState = kBoard_Failed;
		}
		else if (result != 2)
		{
			m_boardState = kBoard_Reading;
		}
		break;
	}
	case kBoard_Reading:
	{
		const int result = Leaderboards_UpdateRead(filter, m_readBoard, m_list);
		if (result == 1)
		{
			if (m_list == 2)
			{
				m_postUpdateStep = kPostStep_Close;
				PopulateFriendTimesList();
				m_boardState = kBoard_Done;
				return;
			}
			UpdateLeaderboardCache();
			UpdateProfileRank();
			OverrideInfoMixed(false);
			m_boardState = kBoard_Done;
			return;
		}
		if (result == -1)
		{
			if (m_list == 2)
			{
				m_postUpdateStep = kPostStep_Close;
			}
			m_boardState = kBoard_Failed;
		}
		break;
	}
	case kBoard_PickGhost:
	{
		const int record = m_ghostRecord;
		if (record < 0)
		{
			m_list = 1;
			m_boardState = kBoard_NextGhost;
			return;  // (the original went on with record -1)
		}
		if (!Leaderboards_HasAttachment(m_list, record))
		{
			m_boardState = kBoard_PageBack;
			return;
		}
		m_list = 1;
		SumoNet::NetOnlineId* const id = Leaderboards_GetOnlineId(1, m_ghostRecord);
		const int result = Leaderboards_StartReadAttachment(filter, m_selectedBoard, m_list, id);
		const int ghost = m_ghostRecord;
		m_boardState = result != -1 ? kBoard_ReadingGhost : kBoard_Failed;
		HotLapSpectre* const spectre = g_online_spectre_data;
		spectre->m_time = static_cast<float>(Leaderboards_GetScore(m_list, ghost)) / 1000.0f;
		spectre->m_character = Leaderboards_GetCharacter(m_list, m_ghostRecord);
		spectre->m_rank = Leaderboards_GetRank(m_list, m_ghostRecord);
		spectre->m_racer = 0;
		strcpy_s(spectre->m_name, 128, Leaderboards_GetName(m_list, m_ghostRecord));
		return;
	}
	case kBoard_ReadingGhost:
	{
		const int result = Leaderboards_UpdateReadAttachment(filter, m_selectedBoard);
		if (result == 1)
		{
			SetupGhost();
			m_boardState = kBoard_NextGhost;
			return;
		}
		if (result == -1)
		{
			m_postUpdateStep = kPostStep_Close;
			m_boardState = kBoard_Failed;
			return;
		}
		break;
	}
	case kBoard_NextGhost:
		if (m_ghostsLeft == 0)
		{
			// then the friends' times
			GetLeaderboardFriendTimes();
			return;
		}
		--m_ghostRecord;
		--m_ghostsLeft;
		m_boardState = kBoard_PickGhost;
		break;
	case kBoard_PageBack:
	{
		const int record = m_ghostRecord;
		if (record == 0)
		{
			if (m_pagesBack < 1)
			{
				m_list = 0;
				if (Leaderboards_StartRead(filter, m_readBoard, 0) == -1)
				{
					m_list = 1;
					m_boardState = kBoard_Failed;
					return;
				}
			}
			else
			{
				--m_pagesBack;
				if (Leaderboards_StartReadPrevious(m_list) == 0)
				{
					m_list = 1;
					m_boardState = kBoard_NextGhost;
					return;
				}
			}
			m_boardState = kBoard_ReadingPage;
			return;
		}
		if (record < 0)
		{
			m_list = 1;
			m_boardState = kBoard_NextGhost;
			return;
		}
		m_ghostRecord = record - 1;
		m_boardState = kBoard_PickGhost;
		return;
	}
	case kBoard_ReadingPage:
	{
		const int result = Leaderboards_UpdateRead(filter, m_readBoard, m_list);
		if (result == 1)
		{
			m_ghostRecord = Leaderboards_GetNumRecords(m_list) - 1;
			m_boardState = kBoard_PickGhost;
			return;
		}
		if (result == -1)
		{
			m_list = 1;
			m_boardState = kBoard_Failed;
		}
		break;
	}
	}
}

// the trophies (locked ones get the lock picture; the first-place icon when every staff ghost
// of a grand prix's four tracks is beaten), then the highlighted grand prix's tracks
void cTimeAttackSelect::OverrideTrophyTextures()
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	char object[50];
	char texture[50];
	for (unsigned int gp = 0; gp < 5; ++gp)
	{
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\TROPHY%d", gp + 1);
		sprintf_s(texture, sizeof(texture), "Trophy_GP%d.tga", gp + 1);
		ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture));
		if (IsGPSelectable(gp) == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("Trophy_Locked.tga"));
		}
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\TROPHY%d", gp + 6);
		sprintf_s(texture, sizeof(texture), "Trophy_GP%d_Mirror.tga", gp + 1);
		ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture));
		if (IsGPSelectable(gp + 5) == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("Trophy_Locked.tga"));
		}
		int beaten[2] = { 0, 0 };
		for (unsigned int half = 0; half < 2; ++half)
		{
			GPInfo* const cup = gps[gp + half * 5];
			for (unsigned int track = 0; track < kTracksPerGP; ++track)
			{
				if (static_cast<unsigned int>(cup->m_events[track].m_track) == Hash("seasidehill"))
				{
					cup->m_events[track].m_track = static_cast<int>(Hash("seasidehill2"));
				}
				const TrackInfo* const record = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[track].m_track));
				if (record != 0 &&
					(!cup->m_events[track].m_mirrored ? record->m_staffGhostsBeaten : record->m_staffGhostsBeatenMirrored) != 0)
				{
					++beaten[half];
				}
			}
		}
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\FIRST_ICON%d", gp + 1);
		if (beaten[0] == kTracksPerGP)
		{
			ToolSceneManager()->ShowObject(Hash(object), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(object), true);
		}
		sprintf_s(object, sizeof(object), "ALT_GP_SELECT\\FIRST_ICON%d", gp + 6);
		if (beaten[1] == kTracksPerGP)
		{
			ToolSceneManager()->ShowObject(Hash(object), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(object), true);
		}
	}
	OverrideTrackTextures(true);
}

// moves the trophy grid highlighter (2 / 4 the other row or the DLC cell, 8 left, 0x10 right,
// wrapping inside the row of five; 0 just redraws it)
void cTimeAttackSelect::Navigate(unsigned int direction)
{
	unsigned int pos = m_uiSelectedTA;
	if (direction != 0)
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Up:
			if (pos <= 4)
			{
				pos = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kDlcGP : pos + 5;
			}
			else
			{
				pos = pos == kDlcGP ? 7 : pos - 5;
			}
			break;
		case cFrontEndManager::Button_Down:
			if (pos <= 4)
			{
				pos += 5;
			}
			else if (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() == 0)
			{
				pos -= 5;
			}
			else
			{
				pos = pos != kDlcGP ? kDlcGP : 2;
			}
			break;
		case cFrontEndManager::Button_Left:
			if (pos == kDlcGP)
			{
				return;
			}
			pos = pos == 0 ? 4 : (pos == 5 ? 9 : pos - 1);
			break;
		case cFrontEndManager::Button_Right:
			if (pos == kDlcGP)
			{
				return;
			}
			pos = pos == 4 ? 0 : (pos == 9 ? 5 : pos + 1);
			break;
		}
		if (m_uiSelectedTA != kDlcGP)
		{
			const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
			GPInfo* const gp = gps[m_uiSelectedTA];
			if (gp->m_new)
			{
				gp->m_new = false;
			}
		}
	}
	cTimeAttackSelect::m_uiSelectedTA = pos;
	char name[50];
	sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	// the highlight animation of a direction, played on an object
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, false);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, false);
			break;
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\HILITEGROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, false);
			break;
		}
	}
	const unsigned int cells = (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kNumGPs + 1 : kNumGPs);
	for (unsigned int option = 0; option < cells; ++option)
	{
		sprintf_s(name, sizeof(name), "ALT_GP_SELECT\\OPTION%d", option + 1);
		if (direction == 0)
		{
			if (option == m_uiSelectedTA)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON_END"), Hash("ON_END"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedTA)
		{
			switch (direction)
			{
			case cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("ON_END"), Hash("ON_END"), PLAYBACK_LINEAR, true);
		}
	}
	if (direction != 0)
	{
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
	HideAllGpStuff();
	if (!PartyManager::IsNetworkAvailableForMaster(false))
	{
		OverrideInfoOffline(true);
	}
}

// moves the track highlighter (two rows of two: 4 up, 2 down, 8 left, 0x10 right; 0 redraws)
// and shows the track's leaderboard; false when the move leaves the grid
bool cTimeAttackSelect::NavigateTrack(unsigned int direction)
{
	unsigned int pos = m_uiSelectedTATrack;
	switch (direction)
	{
	case cFrontEndManager::Button_Left:
		if (pos == 0 || pos == 2)
		{
			return false;
		}
		--pos;
		break;
	case cFrontEndManager::Button_Right:
		if (pos == 1 || pos == 3)
		{
			return false;
		}
		++pos;
		break;
	case cFrontEndManager::Button_Up:
		if (pos <= 1)
		{
			return false;
		}
		pos -= 2;
		break;
	case cFrontEndManager::Button_Down:
		if (pos > 1)
		{
			return false;
		}
		pos += 2;
		break;
	}
	if (m_uiSelectedTA == kDlcGP && pos + 1 > FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2)
	{
		return true;
	}
	if (direction != 0)
	{
		SetTrackNewToFalse();
	}
	cTimeAttackSelect::m_uiSelectedTATrack = pos;
	char name[50];
	sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	// the highlight animation of a direction, played on an object
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("START_UP_START"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}
	for (unsigned int option = 0; option < kTracksPerGP; ++option)
	{
		sprintf_s(name, sizeof(name), "ALT_TRACK_SELECT\\TRACK_OPTION_%d", option + 1);
		if (direction == 0)
		{
			if (option == m_uiSelectedTATrack)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedTATrack)
		{
			switch (direction)
			{
			case cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("START_UP_START"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("UNSELECTED"), Hash("UNSELECTED"), PLAYBACK_LINEAR, true);
		}
	}
	if (direction != 0)
	{
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
	OverrideTrackTextures(false);
	if (!PartyManager::IsNetworkAvailableForMaster(false))
	{
		OverrideInfoOffline(false);
	}
	// the track's board: its number less one, the mirrored boards twenty further on
	bool unlocked = false;
	if (m_uiSelectedTA == kDlcGP)
	{
		const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		// not in the original: the test of the index
		const TrackInfo* const track = (m_uiSelectedTATrack >> 1) < tracks.size() ? tracks[m_uiSelectedTATrack >> 1] : 0;
		if (track != 0)
		{
			const int board = track->m_networkId;
			m_selectedBoard = board - 1;
			if ((m_uiSelectedTATrack & 1) == 0)
			{
				unlocked = track->m_unlocked != 0;
			}
			else
			{
				unlocked = track->m_mirrorUnlocked != 0;
				m_selectedBoard = board + kMirrorBoardOffset - 1;
			}
		}
	}
	else
	{
		const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
		const GPInfo* const gp = gps[m_uiSelectedTA];
		const TrackInfo* const track = gp != 0 ? GameDatabase::GetTrack(static_cast<unsigned int>(gp->m_events[m_uiSelectedTATrack].m_track)) : 0;
		if (track != 0)
		{
			const int board = track->m_networkId;
			m_selectedBoard = board - 1;
			if (!gp->m_events[m_uiSelectedTATrack].m_mirrored)
			{
				unlocked = track->m_unlocked != 0;
			}
			else
			{
				unlocked = track->m_mirrorUnlocked != 0;
				m_selectedBoard = board + kMirrorBoardOffset - 1;
			}
		}
	}
	if (!unlocked)
	{
		if (cMiniLeaderboard::m_bOn)
		{
			cMiniLeaderboard::m_bHide = true;
		}
	}
	else
	{
		cMiniLeaderboard::SetLeaderboard(LeaderboardMode_TimeAttack, m_selectedBoard, false);
		if (!cMiniLeaderboard::m_bOn)
		{
			cMiniLeaderboard::m_bShow = true;
		}
		if (m_caches[m_selectedBoard].m_count != -1)
		{
			OverrideInfoMixed(false);
			return true;
		}
		if (!PartyManager::IsNetworkAvailableForMaster(false))
		{
			return true;
		}
		m_boardState = kBoard_StartRead;
		m_readBoard = m_selectedBoard;
		m_list = 1;
	}
	ClearSlots(true);
	ClearSlots(false);
	return true;
}

void cTimeAttackSelect::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 0;
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		// refresh the master user's friend list
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		platform->m_userManager.GetMasterUser()->m_friendList.Repopulate();
		ToolSceneManager()->CreateScene(Hash("ALT_GP_SELECT"), true, 0);
		OverrideTrophyTextures();
		HideAllGpStuff();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->ChangeTextObjectString(Hash("ALT_GP_SELECT\\TITLE_11"), Hash("WII_DLC_INFO"));
		Navigate(0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("TIME_ATTACK"), Hash("SUBHEADER_TIMEATTACKSELECT"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		const unsigned int cells = (FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() != 0 ? kNumGPs + 1 : kNumGPs);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_GP_SELECT\\BACKER%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, cells, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("ALT_TRACK_SELECT\\TRACK_BACK_%d"), 0x100, 1,
			::cTouchMenuArea::AreaType_Touch, 4, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("ALT_GP_SELECT\\MIDD_BACK"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		const unsigned int help = PartyManager::IsNetworkAvailableForMaster(false) ? TimeAttackHelpHashes[1] : TimeAttackHelpHashes[0];
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), help, true, 3, false, "{A}", Hash("SELECT"),
			"{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\MAINGROUP")) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			cMiniLeaderboard* const leaderboard = new (kMemAlloc) cMiniLeaderboard();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMiniLeaderboard", leaderboard, 75);
			::cMiniLeaderboard::SetCallingScreen("cTimeAttackSelect");
			NextState();
		}
	}
}

void cTimeAttackSelect::Update()
{
	const unsigned int help = PartyManager::IsNetworkAvailableForMaster(false) ? TimeAttackHelpHashes[1] : TimeAttackHelpHashes[0];
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(help, Hash("MENUSCENE"));
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);

	// the trophy grid
	if (m_updateStep == kStep_Grid)
	{
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedTA != kDlcGP)
			{
				if (IsGPSelectable(m_uiSelectedTA) != 0)
				{
					PlaySound(kSound_Select, OutputRouting_Main);
					ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
					ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
					ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TIME_ATTACK_STATS"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
					ClearSlots(false);
					ClearSlots(true);
					Navigate(0);
					m_idleTime = 0.0f;
					m_updateStep = kStep_ToTracks;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
				}
			}
			else
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TIME_ATTACK_STATS"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
				cTimeAttackSelect::m_uiSelectedTATrack = 0;
				Navigate(0);
				m_idleTime = 0.0f;
				m_updateStep = kStep_ToTracks;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
			}
		}
		else
		{
			bool resetIdle = true;
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				m_goBack = 1;
				PlaySound(kSound_Back, OutputRouting_Main);
				NextState();
			}
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				if (m_uiSelectedTA != kDlcGP)
				{
					Navigate(cFrontEndManager::Button_Right);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				if (m_uiSelectedTA != kDlcGP)
				{
					Navigate(cFrontEndManager::Button_Left);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Up) != 0)
			{
				Navigate(cFrontEndManager::Button_Up);
			}
			else if ((buttons & cFrontEndManager::Button_Down) != 0)
			{
				Navigate(cFrontEndManager::Button_Down);
			}
			else if ((buttons & cFrontEndManager::Button_Y) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				cLicence::SetLicenceType(false, 0);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
			else
			{
				m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
				if (!(m_idleTime > kIdlePromptTime))
				{
					resetIdle = false;
				}
				else
				{
					Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
				}
			}
			if (resetIdle)
			{
				m_idleTime = 0.0f;
			}
		}
	}

	// the trophy grid has gone: on to the track selection and its island
	if (m_updateStep == kStep_ToTracks)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			ToolSceneManager()->KillScene(Hash("ALT_GP_SELECT"));
			ToolSceneManager()->CreateScene(Hash("ALT_TRACK_SELECT"), true, 0);
			ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
			OverrideTrackTextures(false);
			HideAllTrackStuff();
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\MAINGROUP"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\TIME_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"),
				Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			ClearSlots(false);
			NavigateTrack(0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
			Setup3dScene();
			m_updateStep = kStep_TracksTransition;
		}
	}
	if (m_updateStep == kStep_TracksTransition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		m_updateStep = kStep_Tracks;
	}

	// the track selection
	if (m_updateStep == kStep_Tracks)
	{
		if ((buttons & cFrontEndManager::Button_Accept) != 0)
		{
			if (m_uiSelectedTA == kDlcGP)
			{
				SetTrackNewToFalse();
				const std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
				if ((m_uiSelectedTATrack >> 1) >= tracks.size())  // not in the original: the test of the index
				{
					return;
				}
				TrackInfo* const track = tracks[m_uiSelectedTATrack >> 1];
				if ((m_uiSelectedTATrack & 1) != 0)
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = true;
					Announcer::PlayAnnouncerShout(static_cast<unsigned int>(track->m_announcerNameMirrorHash), 0, 0, 2000);
				}
				else
				{
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored = false;
					Announcer::PlayAnnouncerShout(static_cast<unsigned int>(track->m_announcerNameHash), 0, 0, 2000);
				}
				PlaySound(kSound_Select, OutputRouting_Main);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackChosen = 1;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pDlcTrack = track;
				NextState();
				m_idleTime = 0.0f;
			}
			else if (IsTrackSelectable(m_uiSelectedTA, m_uiSelectedTATrack) != 0)
			{
				SetTrackNewToFalse();
				PlaySound(kSound_Select, OutputRouting_Main);
				const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
				GPInfo* const cup = gps[m_uiSelectedTA];
				const unsigned int index = m_uiSelectedTATrack;
				if (static_cast<unsigned int>(cup->m_events[index].m_track) == Hash("seasidehill"))
				{
					cup->m_events[index].m_track = static_cast<int>(Hash("seasidehill2"));
				}
				const TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(cup->m_events[index].m_track));
				if (track != 0)
				{
					Announcer::PlayAnnouncerShout(static_cast<unsigned int>(!cup->m_events[index].m_mirrored ? track->m_announcerNameHash : track->m_announcerNameMirrorHash), 0, 0,
						2000);
				}
				GetLeaderboard();
				NextState();
				m_idleTime = 0.0f;
			}
		}
		else
		{
			bool resetIdle = true;
			if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				// back to the trophy grid
				SetTrackNewToFalse();
				PlaySound(kSound_Back, OutputRouting_Main);
				ToolSceneManager()->KillScene(Hash("ALT_TRACK_SELECT"));
				ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
				ToolSceneManager()->CreateScene(Hash("ALT_GP_SELECT"), true, 0);
				OverrideTrophyTextures();
				HideAllGpStuff();
				ToolSceneManager()->ChangeTextObjectString(Hash("ALT_GP_SELECT\\TITLE_11"), Hash("WII_DLC_INFO"));
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_SELECT_GROUP"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TIME_ATTACK_STATS"), Hash("OFF_END"), Hash("OFF_START"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_GP_SELECT\\TRACK_INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"),
					Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				OverrideInfoMixed(true);
				MiniLeaderboard_Hide();
				Navigate(0);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
				m_updateStep = kStep_ToGrid;
			}
			// moving right / down swings the islands forward, left / up back
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				const bool moved = NavigateTrack(cFrontEndManager::Button_Right);
				if (m_uiSelectedTA != kDlcGP && moved)
				{
					AttachIslands(true);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				const bool moved = NavigateTrack(cFrontEndManager::Button_Left);
				if (m_uiSelectedTA != kDlcGP && moved)
				{
					AttachIslands(false);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Up) != 0)
			{
				const bool moved = NavigateTrack(cFrontEndManager::Button_Up);
				if (m_uiSelectedTA != kDlcGP && moved)
				{
					AttachIslands(false);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Down) != 0)
			{
				const bool moved = NavigateTrack(cFrontEndManager::Button_Down);
				if (m_uiSelectedTA != kDlcGP && moved)
				{
					AttachIslands(true);
				}
			}
			else if ((buttons & cFrontEndManager::Button_Y) != 0)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
			else
			{
				m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
				if (!(m_idleTime > kIdlePromptTime))
				{
					resetIdle = false;
				}
				else
				{
					Announcer::PlayAnnouncerShout(HASH_Track_Select, 0, 0, 2000);
				}
			}
			if (resetIdle)
			{
				m_idleTime = 0.0f;
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
	}

	// back on the trophy grid
	if (m_updateStep == kStep_ToGrid)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("ALT_GP_SELECT\\GP_SELECT_GROUP")))
		{
			Navigate(0);
			m_updateStep = kStep_GridTransition;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
	}
	if (m_updateStep == kStep_GridTransition && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		m_updateStep = kStep_Grid;
	}
	if (PartyManager::IsNetworkAvailableForMaster(false))
	{
		LeaderboardUpdate();
	}
}

// area ids: 0.. the trophy cells, 0x100.. the track cells
void cTimeAttackSelect::TouchMenu_AreaPressed(unsigned int area)
{
	const unsigned int kind = area >> 8;
	const unsigned int index = area & 0xFF;
	if (kind == 0)
	{
		if (m_updateStep != kStep_Grid)
		{
			return;
		}
		if (m_uiSelectedTA == index)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
			return;
		}
		cTimeAttackSelect::m_uiSelectedTA = index;
		Navigate(0);
		return;
	}
	if (kind != 1)
	{
		return;
	}
	if (m_updateStep == kStep_Tracks)
	{
		if (m_uiSelectedTATrack == index)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
			return;
		}
		const bool selectable = m_uiSelectedTA == kDlcGP ? index <FeGameDatabaseHelpers::GetAllUnlockedDLCTracks().size() * 2 : IsTrackSelectable(m_uiSelectedTA, index) != 0;
		if (selectable)
		{
			cTimeAttackSelect::m_uiSelectedTATrack = index;
			const bool moved = NavigateTrack(0);
			if (m_uiSelectedTA != kDlcGP && moved)
			{
				AttachIslands(true);
			}
			m_idleTime = 0.0f;
		}
	}
	else if (m_updateStep == kStep_Grid)
	{
		cTimeAttackSelect::m_uiSelectedTATrack = index;
	}
}

// keeps reading the leaderboard (and the ghost to race) before leaving forwards
void cTimeAttackSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Board)
	{
		if (!PartyManager::IsNetworkAvailableForMaster(false) || m_goBack != 0 || m_boardState == kBoard_Failed)
		{
			m_postUpdateStep = kPostStep_Close;
		}
		else if (m_boardState == kBoard_Done)
		{
			m_postUpdateStep = kPostStep_Attachment;
			memcpy(&cTimeAttackSelect::m_SelectedLeaderboardCache, &m_caches[m_selectedBoard], sizeof(m_SelectedLeaderboardCache));
			GetLeaderboardAttachment();
		}
		else
		{
			LeaderboardUpdate();
		}
	}
	if (m_postUpdateStep == kPostStep_Attachment)
	{
		if (!PartyManager::IsNetworkAvailableForMaster(false))
		{
			m_postUpdateStep = kPostStep_Close;
		}
		else
		{
			LeaderboardUpdate();
		}
	}
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_goBack);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		char* const group = m_endGroup;
		if (m_goBack == 0)
		{
			sprintf_s(group, sizeof(m_endGroup), "ALT_TRACK_SELECT\\MAINGROUP");
			ToolSceneManager()->PlayObjectAnimByHash(Hash("ALT_TRACK_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
			NavigateTrack(0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		else
		{
			sprintf_s(group, sizeof(m_endGroup), "ALT_GP_SELECT\\MAINGROUP");
			ToolSceneManager()->PlayObjectAnimByHash(Hash(group), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
			Navigate(0);
		}
		cMiniLeaderboard::TriggerOff();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash(m_endGroup)) && cMiniLeaderboard::m_bHasTriggeredOff &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

// whether any of a grand prix's tracks (or mirrored tracks) is unlocked
bool cTimeAttackSelect::IsGPSelectable(unsigned int gp)
{
	const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
	const GPInfo* const cup = gps[gp];
	for (unsigned int track = 0; track < kTracksPerGP; ++track)
	{
		unsigned int hash = static_cast<unsigned int>(cup->m_events[track].m_track);
		if (hash == Hash("seasidehill"))
		{
			hash = Hash("seasidehill2");
		}
		const TrackInfo* const record = GameDatabase::GetTrack(hash);
		if (record != 0 && (!cup->m_events[track].m_mirrored ? record->m_unlocked : record->m_mirrorUnlocked) != 0)
		{
			return 1;
		}
	}
	return 0;
}
