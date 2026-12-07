#pragma once
// SumoNet::NetPlay's bit-field members (hand-written; the generator includes this header for the
// class): the flags byte (+0x12), the turn word sent to the peers (+0x74) and the requested turn
// (+0x78). Layout from the PC masks (SumoNetPlay.cpp); the names are descriptive.

namespace SumoNet
{
	// +0x12
	struct NetPlayFlags
	{
		unsigned char m_parity : 2;             // bumped after each turn (bit 0 sent)
		unsigned char m_startRequested : 1;     // StartTurn called
		unsigned char m_syncTimeSet : 1;        // the turn's synchronised time is running
	};

	// +0x74
	struct NetPlayTurnWord
	{
		unsigned int m_ready : 1;
		unsigned int m_countDown : 14;          // the turn number counting down to the start
	};

	// +0x78
	struct NetPlayRequestedTurn
	{
		unsigned int m_turn : 14;
	};
}
