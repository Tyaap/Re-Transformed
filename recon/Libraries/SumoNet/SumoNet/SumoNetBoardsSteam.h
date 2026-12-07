// The Steam side shared by the two leaderboard readers (SumoNet::NetBoardsReadFriends and
// SumoNet::NetBoardsReadRanks), written out the same way in each of their functions in the PC
// build: the leaderboard's name and sort order, and one downloaded entry copied into a record.
// A record (NetBoardsRecord, SumoNetBoardsRecord.h) is 0x90 bytes: the global rank, the score widened
// to 64 bits, 8 zero bytes, the user's persona name (0x20 bytes, the last forced to 0), the user's
// Steam id, the 10 detail words, a flag byte (bit 0 set when the Steam id is valid) and the attached UGC handle.
// Not verified against the running game.
#pragma once
#include "SumoNetBoardsRecord.h"
#include "steam_api.h"
#include <stdio.h>
#include <string.h>

namespace SumoNetBoardsSteam
{
	const unsigned int kRecordSize = 0x90;
	const int kDetailCount = 10;
	// a download reads up to 0x20 details into a 0x20-int buffer and keeps the first 10 (every reader
	// has a 0x80-byte buffer and copies 10).
	const int kDownloadDetailCount = 0x20;

	// the boards 45..47 keep their best (highest) score first, the others their lowest time
	inline SteamAPICall_t FindLeaderboard(unsigned int boardId)
	{
		char name[0x80];
		sprintf_s(name, sizeof(name), "Leaderboard %d", boardId);
		ELeaderboardSortMethod sort = k_ELeaderboardSortMethodAscending;
		if (0x2C < boardId && boardId < 0x30)
		{
			sort = k_ELeaderboardSortMethodDescending;
		}
		return SteamUserStats()->FindOrCreateLeaderboard(name, sort, k_ELeaderboardDisplayTypeTimeMilliSeconds);
	}

	// the downloaded entry INDEX copied into the record (a NetBoardsRecord; some readers still keep
	// their records as bytes). It takes the download result: it reads its entries handle
	// after SteamUserStats() (re-verdict pass 2026-11-24)
	inline void ReadEntry(void* to, const LeaderboardScoresDownloaded_t* result, int index)
	{
		NetBoardsRecord* const record = static_cast<NetBoardsRecord*>(to);
		LeaderboardEntry_t entry;
		int details[kDownloadDetailCount];
		SteamUserStats()->GetDownloadedLeaderboardEntry(result->m_hSteamLeaderboardEntries, index, &entry, details, kDownloadDetailCount);
		record->m_score = entry.m_nScore;
		record->m_globalRank = entry.m_nGlobalRank;
		// flag bit 0: the entry has an attachment (a valid UGC handle)
		if (entry.m_hUGC == k_UGCHandleInvalid)
		{
			record->m_flags &= ~1;
		}
		else
		{
			record->m_flags |= 1;
		}
		strncpy(record->m_name, SteamFriends()->GetFriendPersonaName(entry.m_steamIDUser), 0x20);
		record->m_attachmentId.m_low = static_cast<unsigned int>(entry.m_hUGC);
		record->m_attachmentId.m_high = static_cast<unsigned int>(entry.m_hUGC >> 32);
		record->m_user.m_steamId = entry.m_steamIDUser.ConvertToUint64();
		record->m_time = 0;
		record->m_name[0x1F] = 0;
		memcpy(record->m_details, details, sizeof(record->m_details));
	}
}
