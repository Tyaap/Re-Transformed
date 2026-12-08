#pragma once
// The id of a SumoNet match: the Steam lobby id, which the party packets carry as 8 separate bytes and the party state
// compares word by word.
namespace SumoNet
{
	class NetMatchId
	{
	public:
		bool operator==(const NetMatchId& other) const { return m_lobbyId == other.m_lobbyId; }

		union
		{
			unsigned long long m_lobbyId; // +0x0
			struct
			{
				unsigned int m_low; // +0x0
				unsigned int m_high; // +0x4
			};
			unsigned char m_bytes[8];
		};
	};
}
