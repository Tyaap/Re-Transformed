#pragma once
#include "steam_api.h"
#include "SumoNetBoardsRecord.h"

namespace SumoNet { class NetLocals; }

namespace SumoNet
{
class NetBoardsReadLocals
{
public:
	// Guessed: the names. The read of the local user's board entry, in m_state.
	enum StateType { StateType_Idle = 0, StateType_Finding = 1, StateType_Reading = 2, StateType_Done = 3, StateType_Failed = 4 };
	void OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure);  // 0x00481DA0
	void OnEntryDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure);  // 0x00481E70
	void Reset()
	{
		m_state = StateType_Idle;
		m_column = 0;
		m_leaderboard = 0;
	}
	NetBoardsReadLocals();  // 0x00481B90
	~NetBoardsReadLocals();  // 0x00481C10
	void Init(const SumoNet::NetLocals& locals, NetBoardsLocalStore* rankings, int table, int column);  // 0x00481C90
	bool RequestEntries();  // 0x00481E10

	StateType m_state; // +0x0
	NetBoardsUserId m_localUser; // +0x8
	int m_table; // +0x18
	int m_column; // +0x1C
	NetBoardsLocalStore* m_pRankings; // +0x20
	NetBoardRecord m_record; // +0x28
	SteamLeaderboard_t m_leaderboard; // +0xB8
	CCallResult<NetBoardsReadLocals, LeaderboardScoresDownloaded_t> m_rowResult; // +0xC0
	CCallResult<NetBoardsReadLocals, LeaderboardFindResult_t> m_findResult; // +0xE0
};
}
