#pragma once
// SumoNet::NetPlay's bit-field members: the flags byte, the turn word sent to the peers and the requested turn.

namespace SumoNet
{
	// NetPlayFlags::m_parity: the part the peers get. Guessed: the name.
	enum
	{
		kParity_SentMask = 1
	};

	// +0x12
	struct NetPlayFlags
	{
		unsigned char m_parity : 2;             // bumped after each turn (kParity_SentMask sent)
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
