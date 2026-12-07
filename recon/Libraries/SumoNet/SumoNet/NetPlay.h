#pragma once
#include "SumoNetPlayBits.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetOutPacket; }
namespace SumoNet { class NetId; }

namespace SumoNet {
class NetPlay
{
public:
    virtual ~NetPlay(); // 0x00486FF0
    virtual void Init(SumoNet::NetMatch*); // 0x00487040
    virtual void Reset(); // 0x00487100
    void Release();  // 0x004873F0
    virtual void PreUpdate(); // 0x00487120
    virtual void Update(); // 0x00487190
    virtual void MoveToPreTurnState(); // 0x00487370
    virtual void MoveToMidTurnState(); // 0x00487380
    virtual void MoveToPostTurnState(); // 0x004873C0
    virtual void WriteTurnPacket(SumoNet::NetOutPacket&) = 0;
    virtual void ReadTurnPacket(SumoNet::NetInPacket&, int) = 0;
    virtual unsigned char IsTurnOutCome() const = 0;
    virtual void WriteTurnOutComePacket(SumoNet::NetOutPacket&) const = 0;
    virtual void ReadTurnOutComePacket(SumoNet::NetInPacket&) = 0;

    enum StateType { StateType_None = 0, StateType_Joined = 1, StateType_PreTurn = 2, StateType_PreTurnStarted = 3, StateType_PreTurnCountDown = 4, StateType_MidTurn = 5, StateType_PostTurn = 6 };  // the values: Join, MoveTo*State, Update; the enumerator names guessed (after the MoveTo*State functions)
    struct Peer { Peer() : m_id(0) {} union { unsigned short m_id; unsigned char m_idBytes[2]; }; unsigned short m_unused; unsigned int m_flags; };
    void SendReliablePreTurnMessage(Peer &);
    void UpdatePreTurnCountDown(int, Peer &);
    SumoNet::NetMatch *GetMatch() { return m_pMatch; }

    NetPlay(int, int);  // 0x00486FB0
    void StartTurn(int);  // 0x00487250
    bool IsTurnRunning() const;  // 0x00487280
    void RecvPacket(SumoNet::NetInPacket&, void*);  // 0x004872B0
    int GetPreTurnPeerNum() const;  // 0x004873D0
    void * GetPreTurnPeer(int) const;  // 0x004873E0
    void Join();  // 0x004874F0
    static void RecvMessageCallback(int, SumoNet::NetInPacket&, void*, void*);  // 0x004876B0
    static void RecvUnreliableCallback(int, SumoNet::NetInPacket&, void*, void*);  // 0x00487770
    void UpdatePreTurn();  // 0x00487790
    void UpdateTurn();  // 0x00487900
    void UpdatePostTurn();  // 0x00487A80
    bool HavePeersStarted();  // 0x00487BA0
    // SendReliablePreTurnMessage(SumoNet::NetPlay::Peer&);  // 0x00487CA0
    void RecvReliablePreTurnMessage(SumoNet::NetInPacket&);  // 0x00487FD0
    void RecvReliablePostTurnMessage(SumoNet::NetInPacket&);  // 0x00488110
    void RecvReliableMidTurnMessage(SumoNet::NetInPacket&);  // in line only (console build: NetPlay::RecvReliableMidTurnMessage)
    bool FindPreTurnPeer(const SumoNet::NetId& id, int& index) const;  // in line only (console build: NetPlay::FindPreTurnPeer)
    void SendPreTurnStartedUpdatePacket();  // 0x00488160
    void SendTurnUpdatePacket();  // 0x00488270
    void SendUnreliablePacket(const SumoNet::NetOutPacket&);  // 0x00488350
    // UpdatePreTurnCountDown(int, SumoNet::NetPlay::Peer&);  // 0x00488410

    unsigned char m_channelA; // +0x4
    unsigned char m_channelB; // +0x5
    SumoNet::NetMatch * m_pMatch; // +0x8
    StateType m_state; // +0xC
    unsigned short m_seed; // +0x10
    SumoNet::NetPlayFlags m_flags; // +0x12
    unsigned char m_numPreTurnPeers; // +0x13
    Peer m_preTurnPeers[12]; // +0x14
    SumoNet::NetPlayTurnWord m_turnWord; // +0x74
    SumoNet::NetPlayRequestedTurn m_requestedTurn; // +0x78
    int m_time; // +0x7C
    int m_timeStep; // +0x80
    unsigned int m_sequenceBase; // +0x84
};
}
