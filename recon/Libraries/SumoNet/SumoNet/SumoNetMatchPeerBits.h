#pragma once
// The flags of SumoNet::NetMatchPeer, one bool bit-field each.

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
