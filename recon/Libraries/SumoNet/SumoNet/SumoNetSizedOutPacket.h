#pragma once
// SumoNet::NetSizedOutPacket<N>: an out packet with its own N byte buffer (its size in bytes for the base).
#include "NetOutPacket.h"

namespace SumoNet
{
	template <int N>
	class NetSizedOutPacket : public NetOutPacket
	{
	public:
		NetSizedOutPacket()
			: NetOutPacket(m_buffer, N)
		{
		}

	private:
		unsigned char m_buffer[N];
	};
}
