#pragma once
#include "steam_api.h"

struct P2PSessionConnectFail_t;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMessage; }

namespace SumoNet {
class NetSteamClient
{
public:
    // Guessed: the names (the old file-local consts). The connection to the server, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Connecting = 1, StateType_Authorised = 2, StateType_Failed = 3, StateType_Refused = 4 };
    NetSteamClient();  // inlined into NetMatchPresence()
    ~NetSteamClient();  // 0x004805B0
    void Connect(unsigned long long);  // 0x00480610
    void ReceiveMessages();  // 0x004806D0
    bool IsAuthorised() const;  // 0x004808A0
    bool IsFailed() const;  // 0x004808C0
    void Disconnect();  // 0x004808E0
    bool SendToServer(const SumoNet::NetMessage &);  // 0x00480980
    void OnP2PSessionConnectFail(P2PSessionConnectFail_t *);  // 0x00480AC0
    void OnServerDetails(SumoNet::NetInPacket &);  // 0x00480AF0
    // ~NetSteamClient();  // 0x004805B0
    // Connect(unsigned long long);  // 0x00480610
    // ReceiveMessages();  // 0x004806D0
    // IsAuthorised() const;  // 0x004808A0
    // IsFailed() const;  // 0x004808C0
    // Disconnect();  // 0x004808E0
    // SendToServer(const SumoNet::NetMessage&);  // 0x00480980
    // OnP2PSessionConnectFail(P2PSessionConnectFail_t*);  // 0x00480AC0
    // OnServerDetails(SumoNet::NetInPacket&);  // 0x00480AF0

    StateType m_state; // +0x0
    unsigned long long m_serverId; // +0x8
    unsigned long long m_ownerId; // +0x10
    unsigned int m_connectTime; // +0x18
    unsigned int m_serverIP; // +0x1C
    unsigned int m_serverPort; // +0x20
    HAuthTicket m_ticket; // +0x24
    CCallback<SumoNet::NetSteamClient, P2PSessionConnectFail_t, false> m_connectFail; // +0x28
    char m_unknown3C[0x4]; // up to the class size 0x40
};
}
