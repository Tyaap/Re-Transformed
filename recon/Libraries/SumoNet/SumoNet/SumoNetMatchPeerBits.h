#pragma once
// SumoNet::NetMatchPeer's flag byte (+0x2BF8; hand-written, the generator includes this header for
// the class). The PC code reads and writes the bits as bool bit-fields (mov al, [x]; shr al, n;
// and al, 1 and the xor / and / xor merge on the stores), and Reset clears the four with one
// `and 0xF0`. Bit order from the PC masks (SumoNetMatchPeer.cpp); the names are descriptive.

namespace SumoNet
{
	struct NetMatchPeerFlags
	{
		bool m_active : 1;          // bit 0: playing in the round (sent as the peer's ready bit)
		bool m_lobbyReady : 1;      // bit 1
		bool m_lobbyReturn : 1;     // bit 2: asked to go back to the lobby (out of the round)
		bool m_gameEnded : 1;       // bit 3
	};
}
