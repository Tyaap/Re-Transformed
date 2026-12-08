#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/Frontend/cTimeAttackSelect.h"
#include "LeaderboardFEHelpers.h"
#include "NetBoardsUserData.h"
#include "Libraries/Race/Source/Frontend/cScoreBoards.h"
#include "ScoreBoardInfo.h"
#include "VehicleAudioTweaks.h"
#include <new>

namespace SumoNet { class NetOnlineId; }

ScoreBoards* ScoreBoards::s_pInstance;  // 0x00C4EE18
ScoreBoards* g_ScoreBoards_Owned;  // 0x00BD0F48  the instance Leaderboards_Init created
unsigned int g_LeaderboardDifficultyFlags[4] = { 0x30000000u, 0x20000000u, 0x10000000u, 0u };  // 0x00B72C08
// the board ids of each kind of leaderboard, by board index (kind 0, 2 and the rest)
namespace
{
	const unsigned int kBoards_Kind0[10] = {
		101, 102, 103, 104, 105, 106, 107, 108, 109, 110
	};  // 0x00A2B760
	// the last 16 (0 to 15) may be a separate table nothing reads; they run up to kind 2's
	const unsigned int kBoards_Kind1[42] = {
		201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216,
		217, 218, 219, 220, 221, 251, 252, 253, 254, 255, 0, 1, 2, 3, 4, 5,
		6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	};  // 0x00A2B788
	const unsigned int kBoards_Kind2[3] = {
		45, 46, 47
	};  // 0x00A2B830

	const unsigned int kScoreBoardsSize = 176;
}

extern const unsigned int* const g_ScoreBoards_BoardsByKind[3] = {
	kBoards_Kind0, kBoards_Kind1, kBoards_Kind2
};  // 0x00A2B83C

ScoreBoards::~ScoreBoards()
{
	ScoreBoards::s_pInstance = 0;
}

// creates the score boards singleton (0xB0 bytes) and initialises it
void Leaderboards_Init()
{
	void* const memory = ::operator new(kScoreBoardsSize);
	ScoreBoards* const boards = ::new (memory) ScoreBoards();
	ScoreBoards::s_pInstance = boards;
	g_ScoreBoards_Owned = boards;
	ScoreBoards::s_pInstance->Init();
}

void Leaderboards_Release()
{
	if (ScoreBoards::s_pInstance != 0)
	{
		ScoreBoards::s_pInstance->Release();
	}
	if (g_ScoreBoards_Owned != 0)
	{
		delete g_ScoreBoards_Owned;
	}
	g_ScoreBoards_Owned = 0;
}

int Leaderboards_StartRead(int mode, int board, int filter)
{
	// the front end modes are the boards' read types
	int readType = ScoreBoardsBase::kTable_GrandPrix;
	switch (mode)
	{
	case LeaderboardMode_GrandPrix:
		readType = ScoreBoardsBase::kTable_GrandPrix;
		break;
	case LeaderboardMode_TimeAttack:
		readType = ScoreBoardsBase::kTable_TimeAttack;
		break;
	case LeaderboardMode_Matchmaking:
		readType = ScoreBoardsBase::kTable_Matchmaking;
		break;
	}
	return ScoreBoards::s_pInstance->Read(readType, board, filter);
}

unsigned int Leaderboards_StartReadPrevious(int board)
{
	return ScoreBoards::s_pInstance->ReadPrevious(board);
}

unsigned int Leaderboards_StartReadNext(int board)
{
	return ScoreBoards::s_pInstance->ReadNext(board);
}

int Leaderboards_UpdateRead(int mode, int board, int filter)
{
	return ScoreBoards::s_pInstance->Update(mode, board, filter);
}

// reads a record's game clip (the ghost)
int Leaderboards_StartReadAttachment(int filter, int board, int list, SumoNet::NetOnlineId* id)
{
	return ScoreBoards::s_pInstance->ReadGameClip(filter, board, list, id);
}

int Leaderboards_UpdateReadAttachment(int board, int record)
{
	return ScoreBoards::s_pInstance->ReadGameClipUpdate(board, record);
}

// uploads a score; board 0 packs the difficulty (user data m_values[1], at most 3) into the top bits
int Leaderboards_StartWrite(int board, int track, unsigned int score, SumoNet::NetBoards::UserData* data)
{
	if (board == 0)
	{
		int difficulty = static_cast<int>(data->m_values[1]);
		if (difficulty >= 4)
		{
			difficulty = 3;
		}
		score |= g_LeaderboardDifficultyFlags[difficulty];
	}
	return ScoreBoards::s_pInstance->UploadScore(board, track, score, data, 0.0);
}

int Leaderboards_UpdateWrite()
{
	return ScoreBoards::s_pInstance->UploadScoreUpdate(true);
}

int Leaderboards_StartWriteAttachment(int board, int track, int score, void* data, unsigned int size)
{
	return ScoreBoards::s_pInstance->WriteGameClip(board, track, score, data, size);
}

int Leaderboards_UpdateWriteAttachment()
{
	return ScoreBoards::s_pInstance->WriteGameClipUpdate();
}

int Leaderboards_GetMyRecordNumber(int board)
{
	return ScoreBoards::s_pInstance->GetMyRecordNumber(board);
}

int Leaderboards_GetNumRecords(int board)
{
	return ScoreBoards::s_pInstance->GetNumRecords(board);
}

int Leaderboards_GetStartIndex(int board)
{
	return ScoreBoards::s_pInstance->GetStartIndex(board);
}

int Leaderboards_GetTableSize(int board)
{
	return ScoreBoards::s_pInstance->GetTableSize(board);
}

unsigned int Leaderboards_GetRank(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_rank;
}

SumoNet::NetOnlineId* Leaderboards_GetOnlineId(int board, int record)
{
	return ScoreBoards::s_pInstance->GetRecordOnlineID(board, 0, board, record);
}

// the record's 64 bit score (the time in milliseconds)
unsigned __int64 Leaderboards_GetScore(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreLow)) | (static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreHigh)) << 32);
}

// the grand prix score without the difficulty bits (returned widened to 64 bits)
unsigned __int64 Leaderboards_GetScoreGrandPrix(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_scoreLow & 0x0FFFFFFF;
}

// the matchmaking rating: the 64 bit score scaled down by a million (by a hundred thousand
// below a billion)
__int64 Leaderboards_GetScoreMatchmaking(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	const __int64 score = static_cast<__int64>(static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreLow)) |
		(static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreHigh)) << 32));
	if (score >= 1000000000)
	{
		return score / 1000000;
	}
	return score / 100000;
}

unsigned int Leaderboards_GetCharacter(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_detail1;
}

unsigned int Leaderboards_GetDifficulty(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_detail0;
}

unsigned int Leaderboards_GetPlayed(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_firstValues[0];
}

unsigned int Leaderboards_GetWins(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_firstValues[1];
}

unsigned int Leaderboards_GetTop3(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_firstValues[2];
}

// the record's name, cut to 15 characters and a full stop when longer than 16
char* Leaderboards_GetName(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	char* const name = const_cast<char*>(copy.m_pName);    // the name is cut in the record itself
	unsigned int length = 0;
	while (name[length] != 0)
	{
		++length;
	}
	if (length > 16)
	{
		name[15] = '.';
		name[16] = 0;
	}
	return name;
}

bool Leaderboards_HasAttachment(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_hasGameClip != 0;
}

// the game clip just read
unsigned int Leaderboards_GetAttachmentSize()
{
	return ScoreBoards::s_pInstance->m_clipSize;
}

void* Leaderboards_GetAttachmentPtr()
{
	return ScoreBoards::s_pInstance->m_pClipBuffer;
}
