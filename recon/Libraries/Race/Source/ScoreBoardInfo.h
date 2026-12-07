#pragma once
// ScoreBoardInfo: the board entry ScoreBoardsBase::GetInfo fills for one row (hand-written; the names are descriptive).
// 0x58 bytes, in ScoreBoardsBase, filled from a downloaded NetBoardsRecord: the rank, the score halves, the name, whether
// a game clip exists, two detail bytes and the eight detail words from m_details[2] (the first three again in the entry).
// Not verified against the running game.
struct ScoreBoardInfo
{
	int m_rank;                     // +0x00 (NetBoardsRecord::m_globalRank)
	char m_unknown4[0x4];
	int m_scoreLow;                 // +0x08
	int m_scoreHigh;                // +0x0C
	const char* m_pName;            // +0x10 (points into the record)
	unsigned int m_hasGameClip;     // +0x14
	char m_unknown18[0x4];
	unsigned int m_detail1;         // +0x1C (m_detailBytes[1])
	unsigned int m_detail0;         // +0x20 (m_detailBytes[0])
	char m_unknown24[0x4];
	unsigned int m_values[8];       // +0x28 (m_details[2..9])
	unsigned int m_firstValues[3];  // +0x48 (m_details[2..4])
	char m_unknown54[0x4];
};
