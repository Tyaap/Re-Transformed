#pragma once
// Hand-written. The id part of a SumoNet::NetAddr (+0x8): the Steam id of the peer, which the
// address packets carry as 8 separate bytes and the Steam P2P calls take as the 64-bit id.
// The generated header of SumoNet::NetAddrId includes this one (docs/Overrides.csv: hand).
namespace SumoNet {
	union NetAddrId
	{
		unsigned char m_bytes[8];
		unsigned long long m_steamId;
	};
}
