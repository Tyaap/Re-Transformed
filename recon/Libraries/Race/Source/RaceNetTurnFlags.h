#pragma once

// RaceNetPlay +0xB4: the flags of the current turn. The constructor and Reset clear the pair as one
// word (mov word ptr [esi+0B4h], 0), the packet handler sets the received byte, AreResultsSynced and
// IsTurnOutCome read single bytes.
union RaceNetTurnFlags
{
	unsigned short m_pair;
	struct
	{
		unsigned char m_resultsSynced;  // +0x0 the turn's race times arrived
		unsigned char m_outcomeKnown;   // +0x1
	};
};
