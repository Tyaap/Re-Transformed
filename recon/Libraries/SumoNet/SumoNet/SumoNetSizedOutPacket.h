#pragma once
// Hand-written. SumoNet::NetSizedOutPacket<N>: an out packet with its own N byte buffer (its size in bytes for the base).
// The build has RTTI for N = 4, 128, 131, 256, 512 and 2048.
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
