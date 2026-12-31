#pragma once
#include "steam_api.h"
#include "SumoNetBoardsRecord.h"

namespace SumoNet { class NetLocals; }

namespace SumoNet
{
class NetBoardsReadRanks
{
public:
	void OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure);  // 0x004EDB20
	void OnUserEntryDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure);  // 0x004EDBB0
	void OnEntriesDownloaded(LeaderboardScoresDownloaded_t* result, bool ioFailure);  // 0x004EDD80
	void Update();  // 0x0075B850 (empty body)
	void ReadAroundUser(const SumoNet::NetLocals& locals, const NetBoardsUserId*, int table, int column, unsigned char pageSize, bool aroundFlag);  // 0x004ED6C0
	NetBoardsReadRanks(NetBoardsLocalStore* rankings);  // 0x004ED3D0
	~NetBoardsReadRanks();  // 0x004ED4A0
	void Read(const SumoNet::NetLocals& locals, int firstRank, int table, int column, unsigned char pageSize);  // 0x004ED550
	void Reset();  // 0x004ED820
	bool IsBusy() const;  // 0x004ED840
	bool IsError() const;  // 0x004ED860
	unsigned int GetTableSize() const;  // 0x004ED870
	int GetRecordNum() const;  // 0x004ED880
	NetBoardRecord* GetRecord(int index) const;  // 0x004ED890
	bool CanReadPrevious() const;  // 0x004ED8B0
	void ReadPrevious();  // 0x004ED8E0
	bool CanReadNext() const;  // 0x004ED950
	void ReadNext();  // 0x004ED990
	bool GetLocalRecord(int& index) const;  // 0x004ED9F0
	void RequestRead();  // 0x004EDA60
	bool RequestEntries();  // 0x004EDAA0

	unsigned char m_uRecordNum; // +0x0
	NetBoardRecord m_records[12]; // +0x8
	NetBoardRecord m_userRecord; // +0x6C8
	NetBoardsLocalStore* m_pRankings; // +0x758
	int m_eState; // +0x75C
	NetBoardsUserId m_localUser; // +0x760
	unsigned int m_uTableSize; // +0x770
	int m_table; // +0x774
	int m_column; // +0x778
	unsigned char m_boardId; // +0x77C
	unsigned char m_uPageSize; // +0x77D
	bool m_aroundUser; // +0x77E
	bool m_centred; // +0x77F
	int m_iFirstRank; // +0x780
	char m_unknown784[0x4];
	SteamLeaderboard_t m_leaderboard; // +0x788
	CCallResult<NetBoardsReadRanks, LeaderboardScoresDownloaded_t> m_pageResult; // +0x790
	CCallResult<NetBoardsReadRanks, LeaderboardScoresDownloaded_t> m_userResult; // +0x7B0
	CCallResult<NetBoardsReadRanks, LeaderboardFindResult_t> m_findResult; // +0x7D0
};
}
