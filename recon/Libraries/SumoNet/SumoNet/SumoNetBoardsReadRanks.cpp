// Identifiers that are not from the matched symbols
// (ReadPrevious, StartRead, the m_* members, the k* constants, parameter and local names) are
// descriptive guesses. The meaning of the state values is inferred only from StartRead
// (not in this file), which sets 2 when it has asked Steam for the entries and 4
// when it could not.
#include "SlMemory/Common/SlMemory.h"
#include "NetBoardsReadRanks.h"
#include <new>
#include "SumoNetBoardsSteam.h"
#include "NetLocals.h"
#include "SumoNetBoardIds.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	namespace
	{
		enum State
		{
			kState_Idle = 0,
			kState_Finding = 1,    // looking for the leaderboard
			kState_Reading = 2,
			kState_Done = 3,
			kState_Failed = 4
		};
	}

	unsigned int NetBoardsReadRanks::GetTableSize() const
	{
		return m_uTableSize;
	}

	int NetBoardsReadRanks::GetRecordNum() const
	{
		return m_uRecordNum;
	}

	NetBoardsRecord* NetBoardsReadRanks::GetRecord(int index) const
	{
		return const_cast<NetBoardsRecord*>(&m_records[index]);
	}

	bool NetBoardsReadRanks::CanReadPrevious() const
	{
		if (m_eState != kState_Failed && m_eState > 0 && m_eState != kState_Finding &&
			m_eState != kState_Reading && m_uRecordNum != 0 && m_iFirstRank != 0)
		{
			return true;
		}
		return false;
	}

	void NetBoardsReadRanks::ReadPrevious()
	{
		if (m_eState == kState_Failed || m_eState == kState_Finding || m_eState == kState_Reading ||
			!CanReadPrevious())
		{
			m_eState = kState_Failed;
			return;
		}

		m_iFirstRank -= m_uPageSize;
		if (m_iFirstRank < 0)
		{
			m_iFirstRank = 0;
		}
		StartRead();
	}

	bool NetBoardsReadRanks::CanReadNext() const
	{
		if (m_eState != kState_Failed && m_eState > 0 && m_eState != kState_Finding &&
			m_eState != kState_Reading && m_uRecordNum != 0 &&
			static_cast<unsigned int>(m_uPageSize + m_iFirstRank) < m_uTableSize)
		{
			return true;
		}
		return false;
	}

	void NetBoardsReadRanks::ReadNext()
	{
		if (m_eState == kState_Failed || m_eState == kState_Finding || m_eState == kState_Reading ||
			!CanReadNext())
		{
			m_eState = kState_Failed;
			return;
		}

		m_iFirstRank += m_uPageSize;
		StartRead();
	}

	// the local user's record among those read (a guess from the name, as for the friends reader)
	bool NetBoardsReadRanks::GetLocalRecord(int& index) const
	{
		if (m_eState != kState_Failed && m_eState > 0 && m_eState != kState_Finding && m_eState != kState_Reading)
		{
			for (index = 0; index < m_uRecordNum; ++index)
			{
				if (m_records[index].m_user.m_steamIdLow == m_localUser.m_steamIdLow &&
					m_records[index].m_user.m_steamIdHigh == m_localUser.m_steamIdHigh)
				{
					return true;
				}
			}
		}
		return false;
	}
}

// the leaderboard's id by table and column (its low byte)
extern "C" const unsigned int* const g_NetBoardsReadRanks_BoardIds[3] = { s_NetBoardIds_Table0, s_NetBoardIds_Table1, s_NetBoardIds_Table2 };   // 0x00A60400

namespace SumoNet
{
	NetBoardsReadRanks::NetBoardsReadRanks(NetBoardsRankingsData* rankings)
		: m_pRankings(rankings)
	{
		Reset();
	}

	NetBoardsReadRanks::~NetBoardsReadRanks()
	{
		m_leaderboard = 0;
	}

	// a page of a board's global rows (by table and column) from a rank
	void NetBoardsReadRanks::Read(const NetLocals& locals, int firstRank, int table, int column, unsigned char pageSize)
	{
		if (!IsBusy() && locals.GetNumLocals() != 0 && !locals.IsGuest(0) && SteamUserStats() != 0)
		{
			if (HasFailed())
			{
				return;
			}
			memcpy(m_localUser.m_bytes, locals.m_players[0].m_data.m_userId.m_bytes, 0x10);
			m_table = table;
			m_column = column;
			m_boardId = static_cast<unsigned char>(g_NetBoardsReadRanks_BoardIds[table][column]);
			m_uPageSize = pageSize;
			m_iFirstRank = firstRank;
			m_eState = kState_Finding;
			m_leaderboard = 0;
			m_centred = false;
			RaceNetDebugPrintf("Looking for leaderboard %d\n", m_boardId);
			const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(m_boardId);
			if (call != 0)
			{
				m_findResult.Set(call, this, &NetBoardsReadRanks::OnFindLeaderboard);
				return;
			}
		}
		m_eState = kState_Failed;
	}

	// a page of a board's global rows centred on the user's own row (the rank is not used)
	void NetBoardsReadRanks::ReadAroundUser(const NetLocals& locals, const NetBoardsUserId*, int table, int column, unsigned char pageSize, bool aroundFlag)
	{
		if (!IsBusy() && locals.GetNumLocals() != 0 && !locals.IsGuest(0) && SteamUserStats() != 0)
		{
			if (HasFailed())
			{
				return;
			}
			memcpy(m_localUser.m_bytes, locals.m_players[0].m_data.m_userId.m_bytes, 0x10);
			m_table = table;
			m_column = column;
			m_boardId = static_cast<unsigned char>(g_NetBoardsReadRanks_BoardIds[table][column]);
			m_uPageSize = pageSize;
			m_eState = kState_Finding;
			m_leaderboard = 0;
			m_aroundUser = aroundFlag;
			m_centred = true;
			const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(m_boardId);
			if (call != 0)
			{
				m_findResult.Set(call, this, &NetBoardsReadRanks::OnFindLeaderboard);
				return;
			}
		}
		m_eState = kState_Failed;
	}

	void NetBoardsReadRanks::Reset()
	{
		m_eState = kState_Idle;
		m_uRecordNum = 0;
		m_uTableSize = 0;
		m_leaderboard = 0;
	}

	bool NetBoardsReadRanks::IsBusy() const
	{
		return m_eState != kState_Failed && (m_eState == kState_Finding || m_eState == kState_Reading);
	}

	bool NetBoardsReadRanks::HasFailed() const
	{
		if (m_eState == kState_Failed)
		{
			return true;
		}
		return false;
	}

	void NetBoardsReadRanks::StartRead()
	{
		if (SteamUserStats() != 0 && RequestEntries() && m_leaderboard != 0)
		{
			m_eState = kState_Reading;
			return;
		}
		m_eState = kState_Failed;
	}

	// the page's global rows from the first rank (the reader in EAX)
	bool NetBoardsReadRanks::RequestEntries()
	{
		if (SteamUserStats() != 0)
		{
			const SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
				m_leaderboard, k_ELeaderboardDataRequestGlobal,
				m_iFirstRank, m_uPageSize + m_iFirstRank);
			if (call != 0)
			{
				m_pageResult.Set(call, this, &NetBoardsReadRanks::OnEntriesDownloaded);
				return true;
			}
		}
		m_eState = kState_Failed;
		return false;
	}

	// the leaderboard found: the user's own row is read first
	void NetBoardsReadRanks::OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure)
	{
		RaceNetDebugPrintf("Found Leaderboard\n");
		if (result->m_bLeaderboardFound != 0 && !ioFailure)
		{
			m_leaderboard = result->m_hSteamLeaderboard;
			const SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
				m_leaderboard, k_ELeaderboardDataRequestGlobalAroundUser, 0, 0);
			if (call != 0)
			{
				m_userResult.Set(call, this, &NetBoardsReadRanks::OnUserEntryDownloaded);
				return;
			}
		}
		m_eState = kState_Failed;
	}

	// the user's own row kept; a centred read starts half a page above it
	void NetBoardsReadRanks::OnUserEntryDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure)
	{
		if (!ioFailure && SteamUserStats() != 0)
		{
			NetBoardsRecord* const record = &m_userRecord;
			memset(record, 0, sizeof(*record));
			for (unsigned int i = 0; i < static_cast<unsigned int>(result->m_cEntryCount); ++i)
			{
				SumoNetBoardsSteam::ReadEntry(record, result, i);
			}
			if (m_centred)
			{
				if (result->m_cEntryCount == 0)
				{
					m_iFirstRank = 0;
				}
				else
				{
					const int first = record->m_globalRank - (m_uPageSize >> 1);
					m_iFirstRank = first < 0 ? 0 : first;
				}
			}
			StartRead();
			return;
		}
		m_eState = kState_Failed;
	}

	// the page's rows kept (as many as the page holds) with the board's size
	void NetBoardsReadRanks::OnEntriesDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure)
	{
		if (!ioFailure && SteamUserStats() != 0)
		{
			memset(m_records, 0, sizeof(m_records));
			m_uTableSize = SteamUserStats()->GetLeaderboardEntryCount(result->m_hSteamLeaderboard);
			m_uRecordNum = static_cast<unsigned char>(result->m_cEntryCount < m_uPageSize ? result->m_cEntryCount : m_uPageSize);
			for (unsigned int i = 0; i < m_uRecordNum; ++i)
			{
				SumoNetBoardsSteam::ReadEntry(&m_records[i], result, i);
			}
			m_eState = kState_Done;
			return;
		}
		m_eState = kState_Failed;
	}
}
