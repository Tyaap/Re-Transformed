#pragma once
// SumoNet::NetOnlineId (hand-written): a player's online identity, 16 bytes. On PC the Steam id and an
// index (compared by the voice manager and the sound inputs), written to packets
// a byte at a time. The class name is from the original's symbols, the member names are descriptive.

namespace SumoNet
{
	class NetOnlineId
	{
	public:
		union
		{
			struct
			{
				unsigned int m_low;     // +0x0 the Steam id
				unsigned int m_high;    // +0x4
				unsigned char m_index;  // +0x8
			};
			unsigned char m_bytes[16];
			unsigned int m_words[4];
		};
	};
}
