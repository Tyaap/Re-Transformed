#pragma once
// The rankings of a ranked match: the local players read from the boards, then the table of teams
// kept for writing them back. No RTTI.
#include "Libraries/SumoNet/SumoNet/NetBoardsReadLocals.h"
#include "Player.h"
#include "NetLocals.h"
#include "NetMatch.h"
#include <stddef.h>

class NetBoardsRankings
{
public:
	enum State
	{
		kState_Idle = 0,
		kState_Reading = 1,
		kState_Waiting = 2,  // read, until all the players of the match have theirs
		kState_Running = 3,
		kState_Failed = 4
	};

	enum Flags
	{
		kFlag_OrderChanged = 1 << 0,  // the order table was written, the teams need their places
		kFlag_OrderFinal = 1 << 1,    // the order table is the last one
		kFlag_OrderCountShift = 2,    // bits 2-9: the number of teams in the order table
		kFlag_OrderCountMask = 0xFF
	};

	// a team (0x140 bytes) of one player
	struct Team
	{
		unsigned short m_unknown0;  // +0x00
		short m_place;  // +0x02 its index in the order table
		unsigned int m_unknown4;  // +0x04
		SumoNet::NetBoardsRankingsWrite::Player m_players[1];  // +0x08
	};

	NetBoardsRankings();  // 0x004791D0

	void Init(SumoNet::NetMatch* match, NetBoardsRankingsData* data);  // 0x00479270
	void Update();  // 0x00479380
	void UpdateRead();  // 0x004793F0
	void UpdateOrder();  // 0x00479430

	// no locals, no match, nothing read
	void Reset()
	{
		m_locals.Reset();
		m_readUser.Reset();
		m_pMatch = 0;
		m_state = 0;
	}

	int m_state;  // +0x00
	SumoNet::NetMatch* m_pMatch;  // +0x04
	NetBoardsRankingsData* m_pData;  // +0x08
	int m_mode;  // +0x0C 1 once started (the only mode)
	int m_readIndex;  // +0x10
	int m_unknown14;  // +0x14
	SumoNet::NetLocals m_locals;  // +0x18
	SumoNet::NetBoardsReadLocals m_readUser;  // +0x120
	Team m_teams[10];  // +0x220
	unsigned char m_orderFinished;  // +0xEA0
	unsigned char m_unknownEA1[7];  // +0xEA1
	unsigned int m_orderFlags;  // +0xEA8
	unsigned char m_order[10];  // +0xEAC team indices, best first
	unsigned char m_unknownEB6[2];  // +0xEB6
};
