#include "Libraries/Race/Source/Frontend/cScoreBoards.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsReadFriends.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsReadRanks.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include <string.h>
#include <new>

#include "Libraries/SumoNet/SumoNet/NetLocals.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/SumoNet/SumoNet/NetClipOutFile.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsWriteLocals.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

ScoreBoardsBase::~ScoreBoardsBase()
{
	Release();
}

// the constructor: the readers, the writer, the clip transfers and the clip buffer cleared
ScoreBoardsBase::ScoreBoardsBase()
{
	m_pReadRanks = 0;
	m_pReadFriends = 0;
	m_pWrite = 0;
	m_unknown14 = 0;
	m_pClipUpload = 0;
	m_pClipDownload = 0;
	m_pClipBuffer = 0;
	m_clipSize = 0;
}

// A score board shows one of three tables: 0 and 1 are read through the rank reader, 2 through the
// friends reader. A record of either reader keeps its flags (bit 0: it has a game clip); the friends
// reader's GetRecord is the rank reader's (the two are the same function), and a board outside 0 .. 2
// reads a record from address 0, as the PC code does. The first record's first word is its rank
// (1-based) on the rank board and the start index itself on the friends board.
namespace
{
	// the views (Read's mode); Guessed: the names, after cFriendsMenu's filters
	enum Board
	{
		kBoard_Top,
		kBoard_Mine,
		kBoard_Friends
	};
	const unsigned char kRecordFlag_GameClip = 1;
}

// the board ids of each kind of leaderboard (kind 0, 2 and the rest), by board index
unsigned int g_ScoreBoards_ClipBoard;                                // 0x00C4EEC8 (the board of the clip being read)

unsigned int g_ScoreBoards_UploadClipBoard;                          // 0x00C4EEC4 (the board of the clip being written)

void ScoreBoardsBase::Init()
{
	m_pReadRanks = new SumoNet::NetBoardsReadRanks(SumoNet::g_NetManager.GetRankingsData());
	m_pReadFriends = new SumoNet::NetBoardsReadFriends();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	m_pClipBuffer = static_cast<char*>(g_pGlobalAllocator->Alloc(0x20000, 4, 1, 0));
}

// Read: both readers are reset; for a board index and the master player's pad (the kind as for the
// clips) mode 0 reads the top ten ranks, mode 1 the ten around the player, mode 2 the friends' ten. -1
// when there was no board or local player or the read failed at once, else 0.
int ScoreBoardsBase::Read(int kind, int board, int mode)
{
	SumoNet::NetLocals locals;
	m_pReadRanks->Reset();
	m_pReadFriends->Reset();
	int table;
	switch (kind)
	{
	case kTable_GrandPrix:
		table = kTable_GrandPrix;
		break;
	case kTable_TimeAttack:
		table = kTable_TimeAttack;
		break;
	case kTable_Matchmaking:
		table = kTable_Matchmaking;
		break;
	default:
		table = kTable_TimeAttack;
		break;
	}
	if (board < 0 || !locals.Add(static_cast<int>(cFrontEndManager::m_MasterPlayerDevice), false))
	{
		return -1;
	}
	bool failed;
	switch (mode)
	{
	case kBoard_Top:
		m_pReadRanks->Read(locals, 0, table, board, 10);
		failed = m_pReadRanks->HasFailed();
		break;
	case kBoard_Mine:
		m_pReadRanks->ReadAroundUser(locals, locals.GetPlayerDataA(0), table, board, 10, false);
		failed = m_pReadRanks->HasFailed();
		break;
	case kBoard_Friends:
		m_pReadFriends->Read(locals, 0, table, board, 10);
		failed = m_pReadFriends->HasFailed();
		break;
	default:
		return 0;
	}
	return failed ? -1 : 0;
}

unsigned char ScoreBoardsBase::ReadNext(int board)
{
	if (board == kBoard_Friends)
	{
		if (m_pReadFriends->CanReadNext())
		{
			m_pReadFriends->ReadNext();
			return 1;
		}
	}
	else if (m_pReadRanks->CanReadNext())
	{
		m_pReadRanks->ReadNext();
		return 1;
	}
	return 0;
}

unsigned char ScoreBoardsBase::ReadPrevious(int board)
{
	if (board == kBoard_Friends)
	{
		if (m_pReadFriends->CanReadPrevious())
		{
			m_pReadFriends->ReadPrevious();
			return 1;
		}
	}
	else if (m_pReadRanks->CanReadPrevious())
	{
		m_pReadRanks->ReadPrevious();
		return 1;
	}
	return 0;
}

// Update: both readers run (their updates are empty in the PC build); the friends reader answers for
// mode 2, the ranks reader otherwise: 2 while busy, -1 when it failed, 1 when done. Release frees the
// clip buffer (an array) and deletes both readers. WriteGameClipUpdate runs the clip upload: 2 while
// busy, then it is deleted and the answer is -1 when it failed or 1.

int ScoreBoardsBase::Update(int, int, int mode)
{
	SumoNet::NetBoardsReadRanks* const ranks = m_pReadRanks;
	SumoNet::NetBoardsReadFriends* const friends = m_pReadFriends;
	ranks->Update();
	friends->Update();
	if (mode == kBoard_Friends)
	{
		if (friends->IsBusy())
		{
			return 2;
		}
		return friends->HasFailed() ? -1 : 1;
	}
	if (ranks->IsBusy())
	{
		return 2;
	}
	return ranks->HasFailed() ? -1 : 1;
}

// GetInfo fills the board entry shown for a row (0x58 bytes) from a downloaded record (boards 0 / 1 the
// ranks reader, board 2 the friends reader): the rank, the score words, the name, whether a game clip
// exists, two flag bytes and the eight value words (the first three also kept in the record).

ScoreBoardInfo* ScoreBoardsBase::GetInfo(int board, int row)
{
	const NetBoardsRecord* record = 0;
	if (board >= 0)
	{
		if (board <= 1)
		{
			record = m_pReadRanks->GetRecord(row);
		}
		else if (board == kBoard_Friends)
		{
			record = m_pReadFriends->GetRecord(row);
		}
	}
	memset(&m_info, 0, sizeof(m_info));
	m_info.m_rank = record->m_globalRank;
	m_info.m_scoreLow = record->m_scoreLow;
	m_info.m_scoreHigh = record->m_scoreHigh;
	m_info.m_pName = record->m_name;
	m_info.m_hasGameClip = HasGameClip(board, row);
	m_info.m_detail1 = record->m_detailBytes[1];
	m_info.m_detail0 = record->m_detailBytes[0];
	m_info.m_firstValues[0] = record->m_details[2];
	m_info.m_firstValues[1] = record->m_details[3];
	m_info.m_firstValues[2] = record->m_details[4];
	for (int i = 0; i < 8; ++i)
	{
		m_info.m_values[i] = record->m_details[2 + i];
	}
	return &m_info;
}

bool ScoreBoardsBase::HasGameClip(int board, int index)
{
	const NetBoardsRecord* record = 0;
	if (board >= 0)
	{
		if (board > 1)
		{
			if (board == kBoard_Friends)
			{
				record = m_pReadFriends->GetRecord(index);
			}
		}
		else
		{
			record = m_pReadRanks->GetRecord(index);
		}
	}
	return (record->m_flags & kRecordFlag_GameClip) != 0;
}

int ScoreBoardsBase::GetMyRecordNumber(int board)
{
	int record = -1;
	if (board >= 0)
	{
		if (board <= 1)
		{
			if (!m_pReadRanks->GetLocalRecord(record))
			{
				return -1;
			}
		}
		else if (board == kBoard_Friends)
		{
			if (!m_pReadFriends->GetLocalRecord(record))
			{
				return -1;
			}
		}
	}
	return record;
}

int ScoreBoardsBase::GetStartIndex(int board)
{
	if (board == kBoard_Friends)
	{
		if (m_pReadFriends->GetRecordNum() != 0)
		{
			return m_pReadFriends->m_iFirstRank;
		}
	}
	else if (m_pReadRanks->GetRecordNum() != 0)
	{
		return m_pReadRanks->GetRecord(0)->m_globalRank - 1;
	}
	return 0;
}

int ScoreBoardsBase::GetNumRecords(int board)
{
	if (board == kBoard_Friends)
	{
		if (m_pReadFriends != 0)
		{
			return m_pReadFriends->GetRecordNum();
		}
	}
	else if (m_pReadRanks != 0)
	{
		return m_pReadRanks->GetRecordNum();
	}
	return 0;
}

int ScoreBoardsBase::GetTableSize(int board)
{
	if (board == kBoard_Friends)
	{
		return static_cast<int>(m_pReadFriends->GetTableSize());
	}
	return static_cast<int>(m_pReadRanks->GetTableSize());
}

// Uploading a score: as for reading a clip, the master player's pad is the only local player and the kind
// is 0, 1 or 2 (anything else 1); for a board index a board write (0x500 bytes) sends the score (widened
// to 64 bits) with the user data to the rankings. 1 when it was sent, -1 when there was no board or local
// player. The double is not used.

int ScoreBoardsBase::UploadScore(int kind, int board, int score, SumoNet::NetBoards::UserData* userData, double)
{
	SumoNet::NetLocals locals;
	int table;
	switch (kind)
	{
	case kTable_GrandPrix:
		table = kTable_GrandPrix;
		break;
	case kTable_TimeAttack:
		table = kTable_TimeAttack;
		break;
	case kTable_Matchmaking:
		table = kTable_Matchmaking;
		break;
	default:
		table = kTable_TimeAttack;
		break;
	}
	if (board < 0 || !locals.Add(static_cast<int>(cFrontEndManager::m_MasterPlayerDevice), false))
	{
		return -1;
	}
	NetBoardsRankingsData* const rankings = SumoNet::g_NetManager.GetRankingsData();
	NetBoardsWrite* const writer = new NetBoardsWrite();
	m_pWrite = writer;
	writer->Write(locals, rankings, table, board, score, userData);
	return 1;
}

// UploadScoreUpdate: without a write the last result is answered (and, when asked, set to 1 for next
// time); with one it runs: 2 while busy, then the write is deleted and the result is -1 when it failed
// (the clip download's HasFailed, shared with the writer) or 1. ReadGameClipUpdate: for a board index
// with a download running it runs: 2 while busy, 1 when it finished (its size kept), -1 when it failed; a
// finished or failed download is deleted.

int ScoreBoardsBase::UploadScoreUpdate(bool reset)
{
	static int s_nOldValue = 1;                                            // 0x00B99CFC
	NetBoardsWrite* const writer = m_pWrite;
	if (writer == 0)
	{
		const int result = s_nOldValue;
		if (reset)
		{
			s_nOldValue = 1;
		}
		return result;
	}
	writer->Update();
	if (m_pWrite->IsBusy())
	{
		return 2;
	}
	if (m_pWrite->HasFailed())
	{
		delete m_pWrite;
		m_pWrite = 0;
		s_nOldValue = -1;
		return -1;
	}
	delete m_pWrite;
	s_nOldValue = 1;
	m_pWrite = 0;
	return 1;
}

// WriteGameClip: a clip upload (0x7F8 bytes) starts with the score (widened to 64 bits) and the clip data
// for the board; 1 when it started, -1 otherwise.
int ScoreBoardsBase::WriteGameClip(int kind, int board, int score, void* data, int size)
{
	SumoNet::NetLocals locals;
	int table;
	switch (kind)
	{
	case kTable_GrandPrix:
		table = kTable_GrandPrix;
		break;
	case kTable_TimeAttack:
		table = kTable_TimeAttack;
		break;
	case kTable_Matchmaking:
		table = kTable_Matchmaking;
		break;
	default:
		table = kTable_TimeAttack;
		break;
	}
	if (board < 0 || !locals.Add(static_cast<int>(cFrontEndManager::m_MasterPlayerDevice), false))
	{
		return -1;
	}
	m_pClipUpload = new NetClipOutFile();
	g_ScoreBoards_UploadClipBoard = g_ScoreBoards_BoardsByKind[table][board];
	m_pClipUpload->Start(score, data, static_cast<unsigned int>(size), locals, &g_ScoreBoards_UploadClipBoard);
	return 1;
}

int ScoreBoardsBase::ReadGameClip(int kind, int board, int, SumoNet::NetOnlineId* player)
{
	SumoNet::NetLocals locals;
	int table;
	switch (kind)
	{
	case kTable_GrandPrix:
		table = kTable_GrandPrix;
		break;
	case kTable_TimeAttack:
		table = kTable_TimeAttack;
		break;
	case kTable_Matchmaking:
		table = kTable_Matchmaking;
		break;
	default:
		table = kTable_TimeAttack;
		break;
	}
	if (board < 0 || !locals.Add(static_cast<int>(cFrontEndManager::m_MasterPlayerDevice), false))
	{
		return -1;
	}
	m_pClipDownload = new NetClipInFile();
	g_ScoreBoards_ClipBoard = g_ScoreBoards_BoardsByKind[table][board];
	m_clipSize = 0;
	if (m_pClipDownload == 0)
	{
		return -1;
	}
	unsigned long long id[2];
	memcpy(id, player, sizeof(id));
	m_pClipDownload->Start(id, locals, &g_ScoreBoards_ClipBoard, m_pClipBuffer, 0x20000);
	return 1;
}

// a leaderboard row's attachment id: rows of kinds 0 and 1 from the ranks reader, kind 2 from
// the friends reader
SumoNet::NetOnlineId* ScoreBoardsBase::GetRecordOnlineID(int, int table, int kind, int row)
{
	if (table < 0 || row < 0 || kind < 0)
	{
		return 0;
	}
	NetBoardsRecord* record;
	if (kind <= 1)
	{
		record = m_pReadRanks->GetRecord(row);
	}
	else
	{
		if (kind != kBoard_Friends)
		{
			return 0;
		}
		record = m_pReadFriends->GetRecord(row);
	}
	if (record != 0)
	{
		return &record->m_attachmentId;
	}
	return 0;
}

void ScoreBoardsBase::Release()
{
	void* const buffer = m_pClipBuffer;
	if (buffer != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(buffer, 1);
		m_pClipBuffer = 0;
	}
	if (m_pReadRanks != 0)
	{
		delete m_pReadRanks;
		m_pReadRanks = 0;
	}
	if (m_pReadFriends != 0)
	{
		delete m_pReadFriends;
		m_pReadFriends = 0;
	}
}

int ScoreBoardsBase::WriteGameClipUpdate()
{
	m_pClipUpload->Update();
	if (m_pClipUpload->IsBusy())
	{
		return 2;
	}
	if (m_pClipUpload->HasFailed())
	{
		delete m_pClipUpload;
		m_pClipUpload = 0;
		return -1;
	}
	delete m_pClipUpload;
	m_pClipUpload = 0;
	return 1;
}

int ScoreBoardsBase::ReadGameClipUpdate(int, int board)
{
	if (board < 0 || m_pClipDownload == 0)
	{
		return -1;
	}
	m_pClipDownload->Update();
	if (m_pClipDownload->IsBusy())
	{
		return 2;
	}
	if (!m_pClipDownload->HasFailed() && m_pClipDownload->IsDone())
	{
		m_clipSize = m_pClipDownload->GetSize();
		delete m_pClipDownload;
		m_pClipDownload = 0;
		return 1;
	}
	delete m_pClipDownload;
	m_pClipDownload = 0;
	return -1;
}
