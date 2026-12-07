#pragma once
// SumoNet::NetBannedId (hand-written; descriptive name): one entry of NetMatch's list of banned
// players (10 entries, "a banned player is trying to join"). Its used flag and the player's id. The
// constructor is the same as NetCharacter's, and the destructor is an empty function. Not verified
// against the running game.

namespace SumoNet
{
	class NetBannedId
	{
	public:
		NetBannedId() : m_used(0) {}
		~NetBannedId() {}

		unsigned char m_used;           // +0x0
		unsigned char m_pad1[7];
		unsigned long long m_steamId;   // +0x8 compared with the peer's address
	};
}
