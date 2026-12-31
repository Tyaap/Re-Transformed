#pragma once
#include "steam_api.h"
#include "SumoNetAddr.h"

struct P2PSessionConnectFail_t;
struct P2PSessionRequest_t;

namespace SumoNet
{
class NetSocket
{
public:
	NetSocket();  // 0x004758A0
	~NetSocket();  // 0x00475930
	bool Send(const SumoNet::NetAddr& to, const void* data, unsigned int size) const;  // 0x00475970
	bool Recv(void* buffer, int* size, SumoNet::NetAddr* from) const;  // 0x004759F0
	void OnP2PSessionConnectFail(P2PSessionConnectFail_t* failure);  // 0x00475AE0
	void OnP2PSessionRequest(P2PSessionRequest_t* request);  // 0x00475B10
	void Clear() { m_pOpen = 0; m_handle = -1; }  // inline (the end of the constructors)

	unsigned short m_channel; // +0x0
	const unsigned char* m_pOpen; // +0x4
	int m_handle; // +0x8
	CCallback<SumoNet::NetSocket, P2PSessionRequest_t, false> m_sessionRequest; // +0xC
	CCallback<SumoNet::NetSocket, P2PSessionConnectFail_t, false> m_connectFail; // +0x20
};
}
