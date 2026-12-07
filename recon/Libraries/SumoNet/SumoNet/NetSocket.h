#pragma once
#include "steam_api.h"
#include "SumoNetAddr.h"

struct P2PSessionConnectFail_t;
struct P2PSessionRequest_t;

namespace SumoNet {
class NetSocket
{
public:
    NetSocket();  // 0x004758A0
    ~NetSocket();  // 0x00475930
    bool Send(const SumoNet::NetAddr &, const void *, unsigned int) const;  // 0x00475970
    bool Receive(void *, int *, SumoNet::NetAddr *) const;  // 0x004759F0
    void OnP2PSessionConnectFail(P2PSessionConnectFail_t *);  // 0x00475AE0
    void OnP2PSessionRequest(P2PSessionRequest_t *);  // 0x00475B10
    void Clear() { m_pOpen = 0; m_handle = -1; }  // inline (the end of the constructors)
    // NetSocket();  // 0x004758A0
    // ~NetSocket();  // 0x00475930
    // Send(const SumoNet::NetAddr&, const void*, unsigned int) const;  // 0x00475970
    // Receive(void*, int*, SumoNet::NetAddr*) const;  // 0x004759F0
    // OnP2PSessionConnectFail(P2PSessionConnectFail_t*);  // 0x00475AE0
    // OnP2PSessionRequest(P2PSessionRequest_t*);  // 0x00475B10

    unsigned short m_channel; // +0x0
    const unsigned char * m_pOpen; // +0x4
    int m_handle; // +0x8
    CCallback<SumoNet::NetSocket, P2PSessionRequest_t, false> m_sessionRequest; // +0xC
    CCallback<SumoNet::NetSocket, P2PSessionConnectFail_t, false> m_connectFail; // +0x20
};
}
