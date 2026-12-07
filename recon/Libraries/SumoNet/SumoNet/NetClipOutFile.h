#pragma once
#include "NetLocals.h"
#include "steam_api.h"

namespace SumoNet {
class NetClipOutFile
{
public:
    // Guessed: the names (the old file-local consts; Idle the reset value). The upload of a local clip, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Finding = 1, StateType_Uploading = 2, StateType_Done = 3, StateType_Sharing = 4, StateType_Failed = 5 };
    void OnUGCSet(LeaderboardUGCSet_t *, bool);  // 0x004EF160
    void OnFileShared(RemoteStorageFileShareResult_t *, bool);  // 0x004EF190
    void OnScoreUploaded(LeaderboardScoreUploaded_t *, bool);  // 0x004EF210
    void OnFindLeaderboard(LeaderboardFindResult_t *, bool);  // 0x004EF300
    NetClipOutFile();  // 0x004EEF80
    ~NetClipOutFile();  // 0x004EF080
    // OnUGCSet;  // 0x004EF160
    // OnFileShared;  // 0x004EF190
    // OnScoreUploaded;  // 0x004EF210
    // OnFindLeaderboard;  // 0x004EF300

    SumoNet::NetLocals m_locals; // +0x0
    unsigned char m_index; // +0x108
    unsigned int m_boardId; // +0x10C
    void * m_pClip; // +0x110
    int m_clipSize; // +0x114
    int m_score; // +0x118
    int m_extra; // +0x11C
    StateType m_state; // +0x120
    char m_unknown124[0x4];
    SteamLeaderboard_t m_leaderboard; // +0x128
    CCallResult<NetClipOutFile, LeaderboardScoreUploaded_t> m_uploadResult; // +0x130
    CCallResult<NetClipOutFile, LeaderboardFindResult_t> m_findResult; // +0x150
    CCallResult<NetClipOutFile, RemoteStorageFileShareResult_t> m_shareResult; // +0x170
    CCallResult<NetClipOutFile, LeaderboardUGCSet_t> m_ugcSetResult; // +0x190
};
}

namespace SumoNet {
class NetClipInFile
{
public:
    void OnDownloaded(RemoteStorageDownloadUGCResult_t *, bool);  // 0x004EF500
    void Start(const unsigned long long*, void*, unsigned int);  // 0x004EF490
    // OnDownloaded;  // 0x004EF500

    unsigned char m_flags; // +0x0
    void * m_pBuffer; // +0x4
    int m_read; // +0x8
    unsigned int m_bufferSize; // +0xC
    CCallResult<NetClipInFile, RemoteStorageDownloadUGCResult_t> m_result; // +0x10
};
}

class NetClipOutFile
{
public:
    // Guessed: the names (the old file-local consts; Idle the reset value). The clip upload, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Started = 1, StateType_Uploading = 2, StateType_UploadingOther = 3, StateType_Done = 4, StateType_Failed = 5 };
    NetClipOutFile();  // 0x004EE350
    ~NetClipOutFile();  // 0x004EE3A0
    void Start(unsigned long long, const void*, unsigned int, const SumoNet::NetLocals&, const unsigned int*);  // 0x004EE3D0
    void Update();  // 0x004EE4E0
    bool IsBusy() const;  // 0x004EE550
    bool HasFailed() const;  // 0x004EE570
    void Write(const unsigned int*);  // 0x004EE580 [log-string]
    void FinishWrite();  // 0x004EE710
    bool AreUploadsBusy();  // 0x004EE760
    void FreeBuffers();  // 0x004EE7B0

    StateType m_state; // +0x0
    char m_unknown4[0x4];
    SumoNet::NetLocals m_locals; // +0x8
    int m_score; // +0x110
    int m_extra; // +0x114
    const unsigned int * m_pBoardId; // +0x118
    const unsigned int * m_pOtherBoardId; // +0x11C
    void * m_pClip; // +0x120
    unsigned int m_clipSize; // +0x124
    void * m_pCopy; // +0x128
    unsigned int m_copySize; // +0x12C
    char m_unknown130[0x8];
    SumoNet::NetClipOutFile m_uploaders[4]; // +0x138
};

namespace SumoNet { class NetLocals; }

class NetClipInFile
{
public:
    // Guessed: the names (the old file-local consts; Idle the reset value). The clip download, in m_state. NotFound: Update saw the download stop with neither the done nor the failed flag (no old const).
    enum StateType { StateType_Idle = 0, StateType_Downloading = 1, StateType_Done = 2, StateType_NotFound = 3, StateType_Failed = 4 };
    NetClipInFile();  // 0x004EE810
    ~NetClipInFile();  // 0x004EE840
    void Start(const unsigned long long*, const SumoNet::NetLocals&, const unsigned int*, void*, unsigned int);  // 0x004EE870
    void Update();  // 0x004EE8D0
    bool IsBusy() const;  // 0x004EE910
    bool HasFailed() const;  // 0x004EE930
    bool IsDone() const;  // 0x004EE940
    unsigned int GetSize() const;  // 0x004EE960

    StateType m_state; // +0x0
    void * m_pBuffer; // +0x4
    SumoNet::NetClipInFile m_download; // +0x8
};
