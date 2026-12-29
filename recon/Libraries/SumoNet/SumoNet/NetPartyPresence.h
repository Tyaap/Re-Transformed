#pragma once
#include "NetSocket.h"
#include "NetLocals.h"

namespace SumoNet
{
class NetPartyPresence
{
public:
	// m_flags. Guessed: the name.
	enum
	{
		kPresence_SocketOpen = 1
	};

	virtual ~NetPartyPresence(); // 0x00489F40

	NetPartyPresence();

	int m_state; // +0x8
	char m_unknownC[0x4];
	SumoNet::NetLocals m_locals; // +0x10
	char m_unknown118[0x8];
	unsigned long long m_hostId; // +0x120
	unsigned char m_flags; // +0x128
	SumoNet::NetSocket m_socket; // +0x12C
};
}
