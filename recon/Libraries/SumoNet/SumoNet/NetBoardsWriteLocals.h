#pragma once
#include "steam_api.h"
#include "SumoNetBoardsRecord.h"
#include "Libraries/SumoNet/SumoNet/NetLocals.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsReadLocals.h"
#include "Libraries/Race/Source/NetBoardsUserData.h"

namespace SumoNet { class NetLocals; }

namespace SumoNet {
class NetBoardsWriteLocals
{
public:
    // Guessed: the names (the old file-local consts; Idle the reset value). The upload of the local clips, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Finding = 1, StateType_Uploading = 2, StateType_Done = 3, StateType_Sharing = 4, StateType_Failed = 5 };
    void OnUGCSet(LeaderboardUGCSet_t *, bool);  // 0x004EEBE0
    void OnFileShared(RemoteStorageFileShareResult_t *, bool);  // 0x004EEC10
    void OnScoreUploaded(LeaderboardScoreUploaded_t *, bool);  // 0x004EEC80
    void OnFindLeaderboard(LeaderboardFindResult_t *, bool);  // 0x004EEDA0
    NetBoardsWriteLocals();  // 0x004EE980
    ~NetBoardsWriteLocals();  // 0x004EEA20
    void Init(const SumoNet::NetLocals&, NetBoardsRankingsData *, int, int, NetBoardsRecord **);  // 0x004EEAD0 [log-string]
    // in line only (console build names)
    bool IsError() const { return m_state == StateType_Failed; }
    bool IsBusy() const { return !IsError() && (m_state == StateType_Finding || m_state == StateType_Uploading || m_state == StateType_Sharing); }
    // OnUGCSet;  // 0x004EEBE0
    // OnFileShared;  // 0x004EEC10
    // OnScoreUploaded;  // 0x004EEC80
    // OnFindLeaderboard;  // 0x004EEDA0

    NetBoardsRankingsData * m_pRankings; // +0x0
    StateType m_state; // +0x4
    char m_unknown8[0x4];
    int m_table; // +0xC
    int m_column; // +0x10
    unsigned char m_boardId; // +0x14
    NetBoardsRecord * m_pRecord; // +0x18
    int m_newRank; // +0x1C
    SteamLeaderboard_t m_leaderboard; // +0x20
    CCallResult<NetBoardsWriteLocals, LeaderboardScoreUploaded_t> m_uploadResult; // +0x28
    CCallResult<NetBoardsWriteLocals, LeaderboardFindResult_t> m_findResult; // +0x48
    CCallResult<NetBoardsWriteLocals, RemoteStorageFileShareResult_t> m_shareResult; // +0x68
    CCallResult<NetBoardsWriteLocals, LeaderboardUGCSet_t> m_ugcSetResult; // +0x88
};
}

class NetBoardsWrite
{
public:
    // Guessed: the names (the old file-local consts; Idle the reset value). The board write, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Reading = 1, StateType_Writing = 2, StateType_Done = 3, StateType_Failed = 4 };
    bool HasFailed() const { return m_state == StateType_Failed; }  // 0x004EE930 (folded with NetClipInFile::HasFailed)
    NetBoardsWrite();  // 0x004EDFF0
    ~NetBoardsWrite();  // 0x004EE030
    void Write(const SumoNet::NetLocals&, NetBoardsRankingsData *, int, int, unsigned long long, const SumoNet::NetBoards::UserData*);  // 0x004EE050
    void Update();  // 0x004EE130
    bool IsBusy() const;  // 0x004EE180
    void SetRecord(int, unsigned long long, const SumoNet::NetBoards::UserData*);  // 0x004EE1A0
    void Commit();  // 0x004EE270
    void UpdateWriting();  // 0x004EE310

    StateType m_state; // +0x0
    NetBoardsRankingsData * m_pRankings; // +0x4
    int m_table; // +0x8
    int m_column; // +0xC
    SumoNet::NetLocals m_locals; // +0x10
    SumoNet::NetBoardsReadLocals m_reader; // +0x118
    NetBoardsRecord m_records[4]; // +0x218
    SumoNet::NetBoardsWriteLocals m_writer; // +0x458
};
