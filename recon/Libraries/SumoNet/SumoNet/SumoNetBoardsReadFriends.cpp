// The meaning of the state values is inferred only from ReadRequest (not in this file), which sets 2 when it has asked
// Steam for the entries and 4 when it could not. That the two words compared in GetLocalRecord are the local user's id
// is a guess from the function name.
#include "SlMemory/Common/SlMemory.h"
#include "NetBoardsReadFriends.h"
#include "NetBoardsReadRanks.h"
#include "SumoNetBoardsSteam.h"
#include "NetLocals.h"
#include "SumoNetBoardIds.h"
#include <new>

// the leaderboard's id by table and column
extern "C" const unsigned int* const g_NetBoardsReadFriends_BoardIds[3] = { s_NetBoardIds_Table0, s_NetBoardIds_Table1, s_NetBoardIds_Table2 };  // 0x00A604E8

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

	unsigned int NetBoardsReadFriends::GetTableSize() const
	{
		return m_uTableSize;
	}

	int NetBoardsReadFriends::GetRecordNum() const
	{
		return m_uRecordNum;
	}

	// Over the same record array as NetBoardsReadRanks::GetRecord.
	NetBoardRecord* NetBoardsReadFriends::GetRecord(int index) const
	{
		return const_cast<NetBoardRecord*>(&m_records[index]);
	}

	bool NetBoardsReadFriends::CanReadPrevious() const
	{
		return m_eState != kState_Failed && m_eState > 0 && m_eState != kState_Finding &&
			m_eState != kState_Reading && m_uRecordNum != 0 && m_iFirstRank != 0;
	}

	void NetBoardsReadFriends::ReadPrevious()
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
		ReadRequest();
	}

	bool NetBoardsReadFriends::CanReadNext() const
	{
		return m_eState != kState_Failed && m_eState > 0 && m_eState != kState_Finding &&
			m_eState != kState_Reading && m_uRecordNum != 0 &&
			static_cast<unsigned int>(m_uPageSize + m_iFirstRank) < m_uTableSize;
	}

	void NetBoardsReadFriends::ReadNext()
	{
		if (m_eState == kState_Failed || m_eState == kState_Finding || m_eState == kState_Reading ||
			!CanReadNext())
		{
			m_eState = kState_Failed;
			return;
		}

		m_iFirstRank += m_uPageSize;
		ReadRequest();
	}

	// Finds the local user's row among the records that were read; the row index is left in
	// `index` (which is used as the loop counter, so it is changed even when nothing is found).
	bool NetBoardsReadFriends::GetLocalRecord(int& index) const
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

	NetBoardsReadFriends::NetBoardsReadFriends()
	{
		Reset();
	}

	NetBoardsReadFriends::~NetBoardsReadFriends()
	{
		m_leaderboard = 0;
	}

	// the friends' rows of a board (by table and column) from a rank: its leaderboard is found
	// first, then its rows downloaded
	void NetBoardsReadFriends::Read(const NetLocals& locals, int firstRank, int table, int column, unsigned char pageSize)
	{
		if (!IsBusy() && locals.GetNumLocals() != 0 && !locals.IsGuest(0) && SteamUserStats() != 0)
		{
			if (IsError())
			{
				return;
			}
			memcpy(m_localUser.m_bytes, locals.m_players[0].m_data.m_userId.m_bytes, sizeof(m_localUser.m_bytes));
			m_table = table;
			m_column = column;
			const unsigned int boardId = g_NetBoardsReadFriends_BoardIds[table][column];
			m_uPageSize = pageSize;
			m_boardId = boardId;
			m_iFirstRank = firstRank;
			m_eState = kState_Finding;
			m_leaderboard = 0;
			const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(m_boardId);
			if (call != 0)
			{
				m_findResult.Set(call, this, &NetBoardsReadFriends::OnFindLeaderboard);
				return;
			}
		}
		m_eState = kState_Failed;
	}

	void NetBoardsReadFriends::Reset()
	{
		m_eState = kState_Idle;
		m_uRecordNum = 0;
		m_uTableSize = 0;
		m_leaderboard = 0;
	}

	void NetBoardsReadFriends::Update()
	{
	}

	bool NetBoardsReadFriends::IsBusy() const
	{
		return m_eState != kState_Failed && (m_eState == kState_Finding || m_eState == kState_Reading);
	}

	bool NetBoardsReadFriends::IsError() const
	{
		return m_eState == kState_Failed;
	}

	void NetBoardsReadFriends::ReadRequest()
	{
		if (SteamUserStats() != 0 && RequestEntries() && m_leaderboard != 0)
		{
			m_eState = kState_Reading;
			return;
		}
		m_eState = kState_Failed;
	}

	// the friends' rows from the first rank
	bool NetBoardsReadFriends::RequestEntries()
	{
		if (SteamUserStats() != 0)
		{
			const SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
				m_leaderboard, k_ELeaderboardDataRequestFriends,
				m_iFirstRank, m_uPageSize + m_iFirstRank);
			if (call != 0)
			{
				m_scoresResult.Set(call, this, &NetBoardsReadFriends::OnEntriesDownloaded);
				return true;
			}
		}
		m_eState = kState_Failed;
		return false;
	}

	void NetBoardsReadFriends::OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure)
	{
		if (result->m_bLeaderboardFound != 0 && !ioFailure)
		{
			m_leaderboard = result->m_hSteamLeaderboard;
			ReadRequest();
			return;
		}
		m_eState = kState_Failed;
	}

	// the friends' rows kept, up to the array's size (the record count limited to the page)
	void NetBoardsReadFriends::OnEntriesDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure)
	{
		if (!ioFailure && SteamUserStats() != 0)
		{
			memset(m_records, 0, sizeof(m_records));
			m_uTableSize = result->m_cEntryCount;
			// Steam returns every friend's row, whatever the range asked for: no more than there is room for are kept
			const unsigned int room = sizeof(m_records) / sizeof(m_records[0]);
			const unsigned int rows = m_uTableSize < room ? m_uTableSize : room;
			m_uRecordNum = static_cast<unsigned char>(m_uPageSize <= rows ? m_uPageSize : rows);
			for (unsigned int i = 0; i < rows; ++i)
			{
				SumoNetBoardsSteam::ReadEntry(&m_records[i], result, i);
			}
			m_eState = kState_Done;
			return;
		}
		m_eState = kState_Failed;
	}
}
