#pragma once
// Hand-written (docs/Overrides.csv: hand). A SumoNet peer address: whether it is set and the Steam id
// (SumoNetAddrId.h). Defined outside the generated headers' pack(1), with the natural alignment of its
// 64-bit id (the id is padded to it). The constructor clears the address. Member names are
// descriptive.
#include "SumoNetAddrId.h"

namespace SumoNet { class NetInPacket; class NetOutPacket; }

namespace SumoNet {
	class NetAddr
	{
	public:
		NetAddr() { Reset(); }
		~NetAddr() {}
		void Reset() { m_valid = 0; }
		void Read(SumoNet::NetInPacket* packet);  // 0x0047AD40
		void Write(SumoNet::NetOutPacket* packet) const;  // in line only (console build: NetAddr::Write)
		bool operator==(const SumoNet::NetAddr& other) const;  // in line only (console build: NetAddr::operator==)

		unsigned char m_valid;                      // +0x0
		SumoNet::NetAddrId m_id;                  // +0x8
	};
}
