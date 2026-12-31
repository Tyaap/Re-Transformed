#pragma once
#include "SumoNetAddr.h"
#include "NetId.h"

namespace SumoNet
{
class PeerInfo
{
public:
	PeerInfo();  // 0x004779E0
	~PeerInfo();

	SumoNet::NetAddr m_address; // +0x0
	SumoNet::NetId m_peerId; // +0x10
	char m_pad12[0x2];
	char m_unknown14[0x4]; // up to the class size 0x18
};
}
