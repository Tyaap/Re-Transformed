#pragma once
#include "Libraries/Race/Source/ScoreBoardInfo.h"

class NetBoardsWrite;
class NetClipInFile;
class NetClipOutFile;
namespace SumoNet { class NetBoardsReadFriends; }
namespace SumoNet { class NetBoardsReadRanks; }
namespace SumoNet { class NetOnlineId; }
namespace SumoNet { namespace NetBoards { class UserData; }}

class ScoreBoardsBase
{
public:
    // the leaderboard kind Read / UploadScore / WriteGameClip / ReadGameClip take: the NetBoards table (anything
    // else counts as TimeAttack). Guessed: the names, after Leaderboards_StartRead's front end modes.
    enum
    {
        kTable_GrandPrix = 0,
        kTable_TimeAttack = 1,
        kTable_Matchmaking = 2
    };

    virtual ~ScoreBoardsBase(); // 0x00819A00
    virtual void Init(); // 0x00818D60
    virtual void Release(); // 0x008197E0
    virtual int Read(int, int, int); // 0x00818E60
    virtual int Update(int, int, int); // 0x00819020
    virtual int ReadGameClip(int, int, int, SumoNet::NetOnlineId*); // 0x00819610
    virtual int ReadGameClipUpdate(int, int); // 0x00819920
    virtual bool HasGameClip(int, int); // 0x00819170

    ScoreBoardsBase();  // 0x00818D30
    unsigned char ReadNext(int);  // 0x00818F80
    unsigned char ReadPrevious(int);  // 0x00818FD0
    ScoreBoardInfo * GetInfo(int, int);  // 0x008190A0
    int GetMyRecordNumber(int);  // 0x008191B0
    int GetStartIndex(int);  // 0x00819200
    int GetNumRecords(int);  // 0x00819250
    int GetTableSize(int);  // 0x00819280
    int UploadScore(int, int, int, SumoNet::NetBoards::UserData*, double);  // 0x008192A0
    int UploadScoreUpdate(bool);  // 0x008193E0
    int WriteGameClip(int, int, int, void*, int);  // 0x008194B0
    SumoNet::NetOnlineId * GetRecordOnlineID(int, int, int, int);  // 0x00819790
    int WriteGameClipUpdate();  // 0x00819880
    // ~ScoreBoardsBase();  // 0x008199F0

    char m_unknown4[0x4];
    SumoNet::NetBoardsReadRanks * m_pReadRanks; // +0x8
    SumoNet::NetBoardsReadFriends * m_pReadFriends; // +0xC
    NetBoardsWrite * m_pWrite; // +0x10
    unsigned int m_unknown14; // +0x14
    NetClipOutFile * m_pClipUpload; // +0x18
    NetClipInFile * m_pClipDownload; // +0x1C
    char * m_pClipBuffer; // +0x20
    unsigned int m_clipSize; // +0x24
    ScoreBoardInfo m_info; // +0x28
};
