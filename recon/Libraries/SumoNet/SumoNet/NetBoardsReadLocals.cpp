// The reader (0x100 bytes): its state (1 finding, 2 reading, 3 done, 4 failed), the user's 16 byte id
// from the locals, the table and column, the rankings, the user's row (a 0x90 byte record whose word
// is 1 once read), the leaderboard and its two call results (the row and find).
// The constructor, RequestEntries and Read are written as ordinary members.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsReadLocals.h"
#include "NetLocals.h"
#include "SumoNetBoardIds.h"
#include "SumoNetBoardsSteam.h"
#include <new>

// the leaderboard's id by table and column
extern "C" const unsigned int* const g_NetBoardsReadUser_BoardIds[3] = { s_NetBoardIds_Table0, s_NetBoardIds_Table1, s_NetBoardIds_Table2 };   // 0x00A61D50

SumoNet::NetBoardsReadLocals::NetBoardsReadLocals()
{
	m_state = StateType_Idle;
	m_column = 0;
	m_leaderboard = 0;
}

SumoNet::NetBoardsReadLocals::~NetBoardsReadLocals()
{
}

// the user's own row of a board (by table and column): the board is found first
void SumoNet::NetBoardsReadLocals::Read(const SumoNet::NetLocals& locals, NetBoardsRankingsData* rankings, int table, int column)
{
	const int state = m_state;
	if ((state == StateType_Failed || (state != StateType_Finding && state != StateType_Reading)) &&
		!locals.IsGuest(0))
	{
		if (state == StateType_Failed)
		{
			return;
		}
		m_table = table;
		m_column = column;
		m_pRankings = rankings;
		memcpy(m_localUser.m_bytes, locals.m_players[0].m_data.m_userId.m_bytes, 0x10);
		m_state = StateType_Finding;
		m_leaderboard = 0;
		const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(g_NetBoardsReadUser_BoardIds[table][column]);
		if (call != 0)
		{
			m_findResult.Set(call, this, &SumoNet::NetBoardsReadLocals::OnFindLeaderboard);
			return;
		}
	}
	m_state = StateType_Failed;
}

void SumoNet::NetBoardsReadLocals::OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure)
{
	if (result->m_bLeaderboardFound != 0 && !ioFailure)
	{
		m_leaderboard = result->m_hSteamLeaderboard;
		if (SteamUserStats() != 0 && RequestEntries() && m_leaderboard != 0)
		{
			m_state = StateType_Reading;
			return;
		}
	}
	m_state = StateType_Failed;
}

// the user's own row
bool SumoNet::NetBoardsReadLocals::RequestEntries()
{
	if (SteamUserStats() != 0)
	{
		const SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
			m_leaderboard, k_ELeaderboardDataRequestGlobalAroundUser, 0, 0);
		if (call != 0)
		{
			m_rowResult.Set(call, this, &SumoNet::NetBoardsReadLocals::OnEntryDownloaded);
			return true;
		}
	}
	m_state = StateType_Failed;
	return false;
}

void SumoNet::NetBoardsReadLocals::OnEntryDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure)
{
	if (!ioFailure && SteamUserStats() != 0)
	{
		m_state = StateType_Done;
		NetBoardsRecord* const record = &m_record;
		memset(record, 0, sizeof(*record));
		if (result->m_cEntryCount != 1)
		{
			return;
		}
		SumoNetBoardsSteam::ReadEntry(record, result, 0);
		record->m_time = 1;
		return;
	}
	m_state = StateType_Failed;
}
