#pragma once
#include "Libraries/Race/Source/ScoreBoardInfo.h"

class NetBoardsHiScoresWrite;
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
	virtual int Read(int kind, int board, int mode); // 0x00818E60
	virtual int Update(int, int, int mode); // 0x00819020
	virtual int ReadGameClip(int kind, int board, int, SumoNet::NetOnlineId* player); // 0x00819610
	virtual int ReadGameClipUpdate(int, int board); // 0x00819920
	virtual bool HasGameClip(int board, int index); // 0x00819170

	ScoreBoardsBase();  // 0x00818D30
	unsigned char ReadNext(int board);  // 0x00818F80
	unsigned char ReadPrevious(int board);  // 0x00818FD0
	ScoreBoardInfo* GetInfo(int board, int row);  // 0x008190A0
	int GetMyRecordNumber(int board);  // 0x008191B0
	int GetStartIndex(int board);  // 0x00819200
	int GetNumRecords(int board);  // 0x00819250
	int GetTableSize(int board);  // 0x00819280
	int UploadScore(int kind, int board, int score, SumoNet::NetBoards::UserData* userData, double);  // 0x008192A0
	int UploadScoreUpdate(bool reset);  // 0x008193E0
	int WriteGameClip(int kind, int board, int score, void* data, int size);  // 0x008194B0
	unsigned int GetGameClipSize();  // 0x00819780
	char* GetGameClipBuffer();  // 0x004DDBA0 (folded)
	SumoNet::NetOnlineId* GetRecordOnlineID(int, int table, int kind, int row);  // 0x00819790
	int WriteGameClipUpdate();  // 0x00819880

	char m_unknown4[0x4];
	SumoNet::NetBoardsReadRanks* m_pReadRanks; // +0x8
	SumoNet::NetBoardsReadFriends* m_pReadFriends; // +0xC
	NetBoardsHiScoresWrite* m_pWrite; // +0x10
	unsigned int m_unknown14; // +0x14
	NetClipOutFile* m_pClipUpload; // +0x18
	NetClipInFile* m_pClipDownload; // +0x1C
	char* m_pClipBuffer; // +0x20
	unsigned int m_clipSize; // +0x24
	ScoreBoardInfo m_info; // +0x28
	char m_unknown80[0x30];
};
