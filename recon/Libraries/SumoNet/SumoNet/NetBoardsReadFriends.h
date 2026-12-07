#pragma once
#include "steam_api.h"
#include "SumoNetBoardsRecord.h"

namespace SumoNet { class NetLocals; }

namespace SumoNet {
class NetBoardsReadFriends
{
public:
    void OnFindLeaderboard(LeaderboardFindResult_t *, bool);  // 0x004ED120
    void OnEntriesDownloaded(LeaderboardScoresDownloaded_t *, bool);  // 0x004ED190
    void Update() {}  // 0x0075B850 (folded empty body)
    NetBoardsRecord * GetRecord(int index) const;  // 0x004ED890 (folded with NetBoardsReadRanks::GetRecord)
    NetBoardsReadFriends();  // 0x004ECC00
    ~NetBoardsReadFriends();  // 0x004ECC90
    void Read(const SumoNet::NetLocals&, int, int, int, unsigned char);  // 0x004ECD10
    void Reset();  // 0x004ECE60
    bool IsBusy() const;  // 0x004ECE80
    bool HasFailed() const;  // 0x004ECEA0
    unsigned int GetTableSize() const;  // 0x004ECEB0
    int GetRecordNum() const;  // 0x004ECEC0
    bool CanReadPrevious() const;  // 0x004ECED0
    void ReadPrevious();  // 0x004ECF00
    bool CanReadNext() const;  // 0x004ECF60
    void ReadNext();  // 0x004ECFA0
    bool GetLocalRecord(int&) const;  // 0x004ED000
    void StartRead();  // 0x004ED070
    bool RequestEntries();  // 0x004ED0B0
    // OnFindLeaderboard;  // 0x004ED120
    // OnEntriesDownloaded;  // 0x004ED190

    int m_iFirstRank; // +0x0
    char m_unknown4[0x2];
    unsigned char m_uRecordNum; // +0x6
    NetBoardsRecord m_records[101]; // +0x8
    char m_unknown38D8[0x4];
    int m_eState; // +0x38DC
    NetBoardsUserId m_localUser; // +0x38E0
    unsigned int m_uTableSize; // +0x38F0
    int m_table; // +0x38F4
    int m_column; // +0x38F8
    unsigned int m_boardId; // +0x38FC
    unsigned char m_uPageSize; // +0x3900
    char m_pad3901[0x3];
    char m_unknown3904[0x4];
    SteamLeaderboard_t m_leaderboard; // +0x3908
    CCallResult<NetBoardsReadFriends, LeaderboardScoresDownloaded_t> m_scoresResult; // +0x3910
    CCallResult<NetBoardsReadFriends, LeaderboardFindResult_t> m_findResult; // +0x3930
};
}
