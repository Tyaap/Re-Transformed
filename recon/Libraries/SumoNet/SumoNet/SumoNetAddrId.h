#pragma once
// The id part of a SumoNet::NetAddr: the Steam id of the peer, which the address packets carry as 8 separate bytes and
// the Steam P2P calls take as the 64-bit id.
namespace SumoNet
{
	union NetAddrId
	{
		unsigned char m_bytes[8];
		unsigned long long m_steamId;
	};
}
