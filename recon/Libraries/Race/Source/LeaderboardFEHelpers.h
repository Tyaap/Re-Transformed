#pragma once
#include "Libraries/Race/Source/Frontend/cScoreBoards.h"

namespace SumoNet { class NetOnlineId; }

namespace SumoNet { namespace NetBoards { class UserData; } }

// Guessed: the names (after g_LeaderboardNames, which it indexes). The leaderboard a front end menu shows; Leaderboards_StartRead reads GrandPrix / TimeAttack / Matchmaking.
enum LeaderboardMode
{
    LeaderboardMode_Race = 0,
    LeaderboardMode_Battle = 1,
    LeaderboardMode_LuckyDip = 2,
    LeaderboardMode_GrandPrix = 3,
    LeaderboardMode_TimeAttack = 4,
    LeaderboardMode_Matchmaking = 5,
};

// LeaderboardFEHelpers.cpp: its free functions
void Leaderboards_Init();                                                                                     // 0x00703C50
void Leaderboards_Release();                                                                                  // 0x00703CF0
int Leaderboards_StartRead(int mode, int board, int filter);                                                  // 0x00703D20
unsigned int Leaderboards_StartReadPrevious(int board);                                                       // 0x00703D60
unsigned int Leaderboards_StartReadNext(int board);                                                           // 0x00703D80
int Leaderboards_UpdateRead(int mode, int board, int filter);                                                 // 0x00703DA0
int Leaderboards_StartWrite(int board, int track, unsigned int score, SumoNet::NetBoards::UserData* data);  // 0x00703E10
int Leaderboards_UpdateWrite();                                                                               // 0x00703E60
int Leaderboards_StartWriteAttachment(int board, int track, int score, void* data, unsigned int size);        // 0x00703E70
int Leaderboards_UpdateWriteAttachment();                                                                     // 0x00703EA0
int Leaderboards_GetMyRecordNumber(int board);                                                                // 0x00703EB0
int Leaderboards_GetNumRecords(int board);                                                                    // 0x00703ED0
int Leaderboards_GetStartIndex(int board);                                                                    // 0x00703EF0
int Leaderboards_GetTableSize(int board);                                                                     // 0x00703F10
unsigned int Leaderboards_GetRank(int board, int record);                                                     // 0x00703F30
unsigned int Leaderboards_GetCharacter(int board, int record);                                                // 0x00704080
unsigned int Leaderboards_GetDifficulty(int board, int record);                                               // 0x007040C0
unsigned int Leaderboards_GetPlayed(int board, int record);                                                   // 0x00704100
unsigned int Leaderboards_GetWins(int board, int record);                                                     // 0x00704140
unsigned int Leaderboards_GetTop3(int board, int record);                                                     // 0x00704180
char* Leaderboards_GetName(int board, int record);                                                            // 0x007041C0

SumoNet::NetOnlineId* Leaderboards_GetOnlineId(int board, int record);  // 0x00703F70
unsigned __int64 Leaderboards_GetScore(int board, int record);            // 0x00703F90
unsigned __int64 Leaderboards_GetScoreGrandPrix(int board, int record);   // 0x00703FD0
__int64 Leaderboards_GetScoreMatchmaking(int board, int record);          // 0x00704010
unsigned int Leaderboards_GetAttachmentSize();                            // 0x00704250
void* Leaderboards_GetAttachmentPtr();                                    // 0x00704260

extern const unsigned int* const g_ScoreBoards_BoardsByKind[3];             // 0x00A2B83C

class ScoreBoards : public ScoreBoardsBase
{
public:
    virtual ~ScoreBoards(); // 0x00703C00

    static ScoreBoards *s_pInstance;  // 0x00C4EE18
};
