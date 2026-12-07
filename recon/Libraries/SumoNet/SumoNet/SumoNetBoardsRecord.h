#pragma once
// NetBoardsRecord (hand-written; the generator includes it for the leaderboard classes): one
// leaderboard row as the readers download it, the writer fills it and the rankings keep it (0x90
// bytes; see SumoNetBoardsSteam.h). NetBoardsRankingsData is the rankings kept since the start
// (SumoNet::NetManager::GetRankingsData): up to 32 records with their board, the oldest
// replaced when full. The names are descriptive.

#include "Libraries/Race/Source/Frontend/SumoNetOnlineId.h"
// a local user's 16 id bytes (NetLocalPlayerData::m_userId), the Steam id first
struct NetBoardsUserId
{
	union
	{
		unsigned char m_bytes[16];
		unsigned long long m_steamId;
		struct
		{
			unsigned int m_steamIdLow;
			unsigned int m_steamIdHigh;
		};
	};
};

struct NetBoardsRecord
{
	int m_globalRank;                       // +0x00
	char m_unknown4[0x4];
	union
	{
		long long m_score;                  // +0x08 (the downloaded score widened to 64 bits)
		struct
		{
			int m_scoreLow;                 // +0x08 (the score uploaded)
			int m_scoreHigh;                // +0x0C (the writer sets the halves)
		};
	};
	unsigned long long m_time;              // +0x10 (a FILETIME when written; 0 when downloaded)
	char m_name[0x20];                      // +0x18 (the last byte forced to 0)
	NetBoardsUserId m_user;                 // +0x38
	union
	{
		int m_details[10];                  // +0x48
		unsigned char m_detailBytes[0x28];  // (the writer sets them byte by byte)
	};
	unsigned char m_flags;                  // +0x70 (bit 0: a clip attached: the entry's UGC handle is valid)
	char m_pad71[0x3];
	unsigned int m_clipSize;                // +0x74
	void* m_pClipData;                      // +0x78
	char m_unknown7C[0x4];
	SumoNet::NetOnlineId m_attachmentId;  // +0x80 the clip's id for reading it (its UGC handle first; ScoreBoardsBase::GetRecordOnlineID)
};

struct NetBoardsRankingsData
{
	struct Entry
	{
		NetBoardsRecord m_record;           // +0x00
		int m_table;                        // +0x90
		int m_column;                       // +0x94
	};

	Entry m_entries[32];                    // +0x0000
	unsigned char m_count;                  // +0x1300
	char m_pad1301[0x3];
	char m_unknown1304[0x4];
};
