#pragma once
// SumoNet::NetMatchOptions (hand-written; the generator includes it for the class): the bit fields
// of the match options state (NetMatchOptionsState, four words). Layout from the getters
// and setters (masks and shifts of each property); the names follow the state's accessors (the
// original's symbols: GetPlayerMax, GetLevelOption, GetCountDown, GetRoundState, GetRandomSeed...).
// Bit 0 of the first word is read by NetMatch::InitRankings and written first in the packet; "ranked"
// is a descriptive name. The bits past the last field of each word are not seen used.

namespace SumoNet
{
	struct NetMatchOptions
	{
		// +0x0 (state +0x8)
		unsigned int m_ranked : 1;
		unsigned int m_party : 1;
		unsigned int m_playerMax : 4;
		unsigned int m_privateMax : 4;
		unsigned int m_comMax : 3;
		unsigned int m_levelId : 8;
		// +0x4 (state +0xC): three level options of 8 bits; a count down of 63 means none
		unsigned int m_levelOptions : 24;
		unsigned int m_countDown : 6;
		// +0x8 (state +0x10)
		unsigned int m_matchMode : 6;
		unsigned int m_subMatchMode : 8;
		unsigned int m_difficulty : 2;
		unsigned int m_numRounds : 4;
		unsigned int m_roundNum : 4;
		unsigned int m_roundProgress : 7;
		// +0xC (state +0x14)
		int m_randomSeed : 16;
		int m_roundState : 3;
	};
}
