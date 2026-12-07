#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/Frontend/cTimeAttackSelect.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"

#include "NetBoardsUserData.h"

#include "Libraries/Race/Source/Frontend/cScoreBoards.h"
#include "ScoreBoardInfo.h"
#include <new>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace SumoNet { class NetOnlineId; }

ScoreBoards* ScoreBoards::s_pInstance;    // 0x00C4EE18
ScoreBoards* g_ScoreBoards_Owned;          // 0x00BD0F48  the instance Leaderboards_Init created
unsigned int g_LeaderboardDifficultyFlags[4] = { 0x30000000u, 0x20000000u, 0x10000000u, 0u };  // 0x00B72C08  0x30000000, 0x20000000, 0x10000000, 0
// the board ids of each kind of leaderboard, by board index (kind 0, 2 and the rest)
namespace
{
	const unsigned int kBoards_Kind0[10] = {
		0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E
	};    // 0x00A2B760
	// the last 16 (0 to 15) may be a separate table nothing reads; they run up to kind 2's
	const unsigned int kBoards_Kind1[42] = {
		0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8,
		0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05,
		0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F
	};    // 0x00A2B788
	const unsigned int kBoards_Kind2[3] = {
		0x2D, 0x2E, 0x2F
	};    // 0x00A2B830

	const unsigned int kScoreBoardsSize = 0xB0;
}
extern const unsigned int* const g_ScoreBoards_BoardsByKind[3] = {
	kBoards_Kind0, kBoards_Kind1, kBoards_Kind2
};    // 0x00A2B83C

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
	const __int64 score = static_cast<__int64>(static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreLow)) | (static_cast<unsigned __int64>(static_cast<unsigned int>(copy.m_scoreHigh)) << 32));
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
	if (length > 0x10)
	{
		name[0xF] = '.';
		name[0x10] = 0;
	}
	return name;
}

bool Leaderboards_HasAttachment(int board, int record)
{
	const ScoreBoardInfo copy = *ScoreBoards::s_pInstance->GetInfo(board, record);
	return copy.m_hasGameClip != 0;
}

// the game clip just read (ScoreBoardsBase::GetGameClipSize / GetGameClipPtr)
unsigned int Leaderboards_GetAttachmentSize()
{
	return ScoreBoards::s_pInstance->m_clipSize;
}

void* Leaderboards_GetAttachmentPtr()
{
	return ScoreBoards::s_pInstance->m_pClipBuffer;
}
