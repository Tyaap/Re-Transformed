#pragma once
// A SumoNet peer address: whether it is set and the Steam id (SumoNetAddrId.h). With the natural alignment of its
// 64-bit id (the id is padded to it). The constructor clears the address.
#include "SumoNetAddrId.h"

namespace SumoNet { class NetInPacket; class NetOutPacket; }

namespace SumoNet
{
	class NetAddr
	{
	public:
		NetAddr() { Reset(); }
		~NetAddr() {}
		void Reset() { m_valid = 0; }
		void Read(SumoNet::NetInPacket* packet);  // 0x0047AD40
		void Write(SumoNet::NetOutPacket* packet) const;
		bool operator==(const SumoNet::NetAddr& other) const;

		unsigned char m_valid; // +0x0
		SumoNet::NetAddrId m_id; // +0x8
	};
}
