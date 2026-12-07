#pragma once
#include "SumoNetPacketManagerClasses.h"
#include "HostManager.h"
#include "SumoNetPartyState.h"
#include "NetPartyPeer.h"
#include "NetPartyPresence.h"
#include "NetPacketFlowControl.h"
#include "NetLocals.h"
#include "NetSocket.h"

namespace SumoNet { class NetPacketManager; class NetInCoalescePacket; }

namespace SumoNet {
class NetParty
{
public:
    virtual ~NetParty(); // 0x00485040

    void Update();
    void ReadPackets();
    void UpdatePartyMatch();
    void Init(bool joining);
    void UpdateState();
    static void HeartBeatCB(int channel, SumoNet::NetInPacket &packet, void *peer, void *data);

    NetParty();  // 0x00484E70
    void Reset();  // 0x004851E0
    // Init(bool);  // 0x00485390
    // Update();  // 0x00485670
    // UpdateState();  // 0x004856C0
    void PartyUpdate();  // 0x004857C0
    // UpdatePartyMatch();  // 0x00485C30
    void UpdatePeers();  // 0x00485CB0
    // ReadPackets();  // 0x00485E00
    void ReadPacket(SumoNet::NetInCoalescePacket&, const SumoNet::NetAddr&);  // 0x00485ED0
    void ReadPacket_JoinResponse(SumoNet::NetInPacket&, SumoNet::NetPartyPeer*);  // 0x00486130
    void ReadPacket_Ping(SumoNet::NetPartyPeer*);  // 0x004861A0
    void InParty();  // 0x00486230
    void RemovePeer(SumoNet::NetPartyPeer*);  // 0x00486270
    static void NewPeerCB(const SumoNet::NetAddr&, const int&, void*);  // 0x00486310
    void OnNewPeer(const SumoNet::NetAddr&, const int&);  // 0x00486330
    static void PeerDeadCB(const int&, void*);  // 0x004864A0
    SumoNet::NetPartyPeer * GetPeer(const SumoNet::NetAddr&);  // 0x004864E0
    static void PacketManagerSend(const SumoNet::NetOutPacket&, void*, void*);  // 0x00486520
    static int PacketHeaderSize(int, void*);  // 0x00486550
    static void PeerJoinSyncCB(void*);  // 0x00486570
    static void PeerDataCB(int, SumoNet::NetInPacket&, void*, void*);  // 0x00486580
    static void LocalPeerDataChangedCB(const SumoNet::NetOutPacket&, void*);  // 0x004865A0
    void SendPeerData(const SumoNet::NetPartyPeer*);  // 0x004865C0

    // Guessed: the names. m_state: Init runs from Starting (Joining after it), Joined when the host synced
    // my states, Running when my peer runs; Offline is Init without the network.
    enum StateType { StateType_Idle = 0, StateType_Starting = 1, StateType_Joining = 2, StateType_Joined = 3, StateType_Running = 4, StateType_Offline = 5, StateType_Failed = 6 };

    int m_state; // +0x8
    SumoNet::NetPartyPresence m_presence; // +0x10
    char m_unknown170[0x8];
    unsigned char m_creating; // +0x178
    char m_pad179[0x3];
    char m_unknown17C[0x4];
    SumoNet::NetSocket m_socket; // +0x180
    SumoNet::NetPacketFlowControl m_flowControl; // +0x1B4
    SumoNet::NetPacketManager m_packetManager; // +0x208
    SumoNet::HostManager m_hostManager; // +0xDD81C
    SumoNet::NetPartyState m_partyState; // +0xDDA90
    int m_nextPeerId; // +0xDDB20
    char m_unknownDDB24[0x4];
    SumoNet::NetLocals m_locals; // +0xDDB28
    unsigned int m_numPeers; // +0xDDC30
    SumoNet::NetPartyPeer m_peerSlots[4]; // +0xDDC38
    SumoNet::NetPartyPeer * m_pMyPeer; // +0xDF2B8
    SumoNet::NetPartyPeer * m_pHostPeer; // +0xDF2BC
    unsigned char m_host; // +0xDF2C0
    unsigned char m_joinedPartyMatch; // +0xDF2C1
    char m_padDF2C2[0x2];
    char m_unknownDF2C4[0x4]; // up to the class size 0xDF2C8
};
}
