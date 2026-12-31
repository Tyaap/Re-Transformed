#pragma once

// The flags of the current turn. The constructor and Reset clear the pair as one word, the packet
// handler sets the received byte, and AreResultsSynchronised and IsTurnOutCome read single bytes.
union RaceNetTurnFlags
{
	unsigned short m_pair;
	struct
	{
		unsigned char m_resultsSynced; // +0x0 the turn's race times arrived
		unsigned char m_outcomeKnown; // +0x1
	};
};
