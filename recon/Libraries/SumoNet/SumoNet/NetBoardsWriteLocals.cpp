// NetBoardsHiScoresWrite (0x500 bytes) uploads a score for each signed in local player: its state (1 reading
// the users' rows, 2 writing, 3 done, 4 failed), the rankings, the table and column, a copy of the
// locals, a reader of the users' own rows, a record per local (0x90 bytes each, laid out as the
// readers' records) and the writer. SumoNet::NetBoardsWriteLocals (0xA8 bytes) finds the board, uploads the
// first record's score (keeping the best) and, when the record has a clip (bit 0, its size and
// data), writes it to Steam Cloud, shares it and attaches it to the board. Its state: 1 finding,
// 2 uploading, 4 sharing the clip, 3 done, 5 failed.
#include "SlMemory/Common/SlMemory.h"
#include "NetBoardsReadLocals.h"
#include "NetBoardsWriteLocals.h"
#include "NetLocals.h"
#include "SumoNetBoardIds.h"
#include "SumoNetBoardsSteam.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SumoNetSupport.h"
#include <new>
#include <windows.h>

// the leaderboard's id by table and column (its low byte)
extern "C" const unsigned int* const g_NetBoardsWriteLocals_BoardIds[3] = { s_NetBoardIds_Table0, s_NetBoardIds_Table1, s_NetBoardIds_Table2 };  // 0x00A60160

SumoNet::NetBoardsWriteLocals::NetBoardsWriteLocals()
{
	m_state = StateType_Idle;
	m_column = 0;
	m_leaderboard = 0;
}

SumoNet::NetBoardsWriteLocals::~NetBoardsWriteLocals()
{
	m_leaderboard = 0;
}

// the first record's score written to a board (by table and column): its leaderboard is found first
void SumoNet::NetBoardsWriteLocals::Init(const SumoNet::NetLocals& locals, NetBoardsLocalStore* rankings, int table, int column, NetBoardRecord** records)
{
	const int state = m_state;
	if (!IsBusy() && !locals.IsGuest(0) && records[0] != 0)
	{
		if (state == StateType_Failed)
		{
			return;
		}
		m_column = column;
		m_pRankings = rankings;
		m_table = table;
		m_pRecord = records[0];
		m_newRank = 0;
		m_leaderboard = 0;
		m_boardId = static_cast<unsigned char>(g_NetBoardsWriteLocals_BoardIds[table][column]);
		m_state = StateType_Finding;
		const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(m_boardId);
		if (call != 0)
		{
			m_findResult.Set(call, this, &SumoNet::NetBoardsWriteLocals::OnFindLeaderboard);
			return;
		}
	}
	else
	{
		RaceNetDebugPrintf("SumoNet::NetBoardsWriteLocals::Init - unable to start processing\n");
	}
	m_state = StateType_Failed;
}

void SumoNet::NetBoardsWriteLocals::OnUGCSet(LeaderboardUGCSet_t* result, bool ioFailure)
{
	if (result->m_eResult == k_EResultOK && !ioFailure)
	{
		m_state = StateType_Done;
		return;
	}
	m_state = StateType_Failed;
}

// the shared clip attached to the board
void SumoNet::NetBoardsWriteLocals::OnFileShared(RemoteStorageFileShareResult_t* result, bool ioFailure)
{
	if (result->m_eResult == k_EResultOK && !ioFailure)
	{
		const SteamAPICall_t call = SteamUserStats()->AttachLeaderboardUGC(m_leaderboard, result->m_hFile);
		if (call != 0)
		{
			m_ugcSetResult.Set(call, this, &SumoNet::NetBoardsWriteLocals::OnUGCSet);
			return;
		}
	}
	m_state = StateType_Failed;
}

// the score uploaded: a new rank is kept with the rankings; a clip is written to Steam Cloud
// (named after the board, when it fits the quota) and shared
void SumoNet::NetBoardsWriteLocals::OnScoreUploaded(LeaderboardScoreUploaded_t* result, bool ioFailure)
{
	if (result->m_bSuccess != 0 && !ioFailure && SteamUserStats() != 0)
	{
		if (result->m_bScoreChanged != 0)
		{
			m_newRank = result->m_nGlobalRankNew;
			NetBoardsLocalStore_SyncOut(m_pRankings, m_table,
				m_column, m_pRecord);
		}
		if ((m_pRecord->m_flags & NetBoardRecord::kRecordFlag_GameClip) == 0)
		{
			m_state = StateType_Done;
			return;
		}
		if (SteamRemoteStorage() == 0)
		{
			return;
		}
		int total = 0;
		int available = 0;
		SteamRemoteStorage()->GetQuota(&total, &available);
		if (static_cast<unsigned int>(available) >= m_pRecord->m_clipSize)
		{
			const char* const name = SteamUserStats()->GetLeaderboardName(result->m_hSteamLeaderboard);
			if (SteamRemoteStorage()->FileWrite(name, m_pRecord->m_pClipData, m_pRecord->m_clipSize))
			{
				const SteamAPICall_t call = SteamRemoteStorage()->FileShare(name);
				if (call != 0)
				{
					m_state = StateType_Sharing;
					m_shareResult.Set(call, this, &SumoNet::NetBoardsWriteLocals::OnFileShared);
					return;
				}
			}
		}
	}
	m_state = StateType_Failed;
}

// the board found: the record's score uploaded with its details, the best kept
void SumoNet::NetBoardsWriteLocals::OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure)
{
	if (result->m_bLeaderboardFound != 0 && !ioFailure && SteamUserStats() != 0)
	{
		m_leaderboard = result->m_hSteamLeaderboard;
		m_state = StateType_Uploading;
		// the details are taken before the interface call, the score after it
		const int* const details = m_pRecord->m_details;
		const SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(
			m_leaderboard, k_ELeaderboardUploadScoreMethodKeepBest,
			m_pRecord->m_scoreLow, details, SumoNetBoardsSteam::kDetailCount);
		if (call != 0)
		{
			m_uploadResult.Set(call, this, &SumoNet::NetBoardsWriteLocals::OnScoreUploaded);
			return;
		}
	}
	m_state = StateType_Failed;
}

NetBoardsHiScoresWrite::NetBoardsHiScoresWrite()
{
	m_state = StateType_Idle;
}

NetBoardsHiScoresWrite::~NetBoardsHiScoresWrite()
{
}

// a score for every local player (the locals must not be guests, and every one signed in): the
// users' own rows are read first; each local's record gets the score and the details
void NetBoardsHiScoresWrite::Write(const SumoNet::NetLocals& locals, NetBoardsLocalStore* rankings, int table, int column, unsigned long long score,
	const SumoNet::NetBoards::UserData* details)
{
	if (!IsBusy() && !locals.IsGuest(0))
	{
		if (m_state == StateType_Failed)
		{
			return;
		}
		for (int i = 0; i < locals.GetNumLocals(); ++i)
		{
			const SumoNet::NetLocalPlayer& player = locals.m_players[i];
			if (!locals.IsGuest(i) && !m_locals.Add(player.m_padIndex, false))
			{
				m_state = StateType_Failed;
				return;
			}
		}
		m_table = table;
		m_pRankings = rankings;
		m_state = StateType_Reading;
		m_column = column;
		m_reader.Init(m_locals, rankings, table, column);
		for (int i = 0; i < m_locals.m_count; ++i)
		{
			SetupRecord(i, score, details);
		}
		return;
	}
	m_state = StateType_Failed;
}

// the users' rows read: the records written
void NetBoardsHiScoresWrite::Update()
{
	const int state = m_state;
	if (state == StateType_Failed)
	{
		return;
	}
	if (state == StateType_Reading)
	{
		if (m_reader.m_state == SumoNet::NetBoardsReadLocals::StateType_Failed)
		{
			m_state = StateType_Failed;
		}
		else if (m_reader.m_state == SumoNet::NetBoardsReadLocals::StateType_Failed ||
			(m_reader.m_state != SumoNet::NetBoardsReadLocals::StateType_Finding &&
			m_reader.m_state != SumoNet::NetBoardsReadLocals::StateType_Reading))
		{
			m_state = StateType_Writing;
			SetupWrite();
		}
	}
	else if (state == StateType_Writing)
	{
		UpdateWrite();
	}
}

bool NetBoardsHiScoresWrite::IsBusy() const
{
	return m_state != StateType_Failed && 0 < m_state && m_state < StateType_Done;
}

// a local's record: the score and extra word, its name and id from the locals' slot (the active one), and the details
// (two bytes and eight words)
void NetBoardsHiScoresWrite::SetupRecord(int index, unsigned long long score, const SumoNet::NetBoards::UserData* details)
{
	NetBoardRecord* const record = &m_records[index];
	memset(record, 0, sizeof(*record));
	record->m_scoreHigh = static_cast<int>(score >> 32);
	record->m_scoreLow = static_cast<int>(score);
	const SumoNet::NetLocalPlayer& player = m_locals.m_players[index];
	const char* const name = (player.m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) == 0 ? player.m_data.m_name : player.m_data.m_guestName;
	strncpy_s(record->m_name, sizeof(record->m_name), name, sizeof(record->m_name) - 1);
	record->m_name[sizeof(record->m_name) - 1] = 0;
	memcpy(record->m_user.m_bytes, player.m_data.m_userId.m_bytes, sizeof(record->m_user.m_bytes));
	record->m_detailBytes[1] = static_cast<unsigned char>(details->m_values[0]);
	record->m_detailBytes[0] = static_cast<unsigned char>(details->m_values[1]);
	memcpy(&record->m_detailBytes[8], &details->m_values[2], sizeof(details->m_values) - 2 * sizeof(details->m_values[0]));
}

// the records stamped with the time and handed to the writer
void NetBoardsHiScoresWrite::SetupWrite()
{
	FILETIME now;
	GetSystemTimeAsFileTime(&now);
	const unsigned long long time = (static_cast<unsigned long long>(now.dwHighDateTime) << 32) + now.dwLowDateTime;
	NetBoardRecord* records[4] = { 0, 0, 0, 0 };
	bool any = false;
	for (int i = 0; i < m_locals.m_count; ++i)
	{
		NetBoardRecord* const record = &m_records[i];
		records[i] = record;
		if (record != 0)
		{
			record->m_time = time;
			any = true;
		}
	}
	if (any)
	{
		m_writer.Init(m_locals,
			m_pRankings, m_table, m_column, records);
	}
}

// the writer finished or failed
void NetBoardsHiScoresWrite::UpdateWrite()
{
	const int writerState = m_writer.m_state;
	if (writerState == SumoNet::NetBoardsWriteLocals::StateType_Failed)
	{
		m_state = StateType_Failed;
		return;
	}
	if (writerState == SumoNet::NetBoardsWriteLocals::StateType_Failed ||
		(writerState != SumoNet::NetBoardsWriteLocals::StateType_Finding &&
		writerState != SumoNet::NetBoardsWriteLocals::StateType_Uploading &&
		writerState != SumoNet::NetBoardsWriteLocals::StateType_Sharing))
	{
		m_state = StateType_Done;
	}
}
