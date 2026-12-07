#pragma once
#include "NetMatchPresence.h"
#include "NetMatchPeer.h"
#include "SumoNetPacketManagerClasses.h"
#include "SumoNetNotifications.h"
#include "NetMatchState.h"
#include "NetMatchSetupState.h"
#include "NetMatchOptionsState.h"
#include "HostManager.h"
#include "NetPacketFlowControl.h"
#include "NetLocals.h"
#include "NetSocket.h"
#include "SumoNetMatchRosterGenerator.h"
#include "NetPeerListState.h"

namespace SumoNet { class NetPacketManager; class NetOnlineId; class NetInCoalescePacket; }

struct GameLobbyJoinRequested_t;

namespace SumoNet {
class NetMatch
{
public:
    void ReliableSend(const SumoNet::NetId &to, const SumoNet::NetOutPacket &packet, int channel, int priority, void (*onAck)(int, SumoNet::NetInPacket &, void *, void *), void *ackData);
    void RegisterCallback(SumoNet::NetPacketManager::DeliveryType, int, void (*)(int, SumoNet::NetInPacket &, void *, void *), void *);  // 0x00473410
    enum StateType { StateType_Idle = 0, StateType_Starting = 1, StateType_Connecting = 2, StateType_Running = 3, StateType_Failed = 4, StateType_Error = 5 };  // the values: Host / Join (1), Update (2..4), IsRunning / IsError / IsBusy; guessed names (the type name after NetPlay::StateType)
    // Guessed: the names. Host / Join flags (kFlag_Party is passed but read by neither).
    enum { kFlag_Lan = 0x1, kFlag_Invited = 0x2, kFlag_PresenceOption = 0x4, kFlag_Party = 0x8 };
    void WriteLobbyData(SumoNet::NetOutPacket &);  // 0x00474520
    void InitChannel(SumoNet::NetPacketManager::DeliveryType, int, bool, bool);  // 0x004733E0
    void UnregisterCallback(SumoNet::NetPacketManager::DeliveryType, int);  // 0x00473420
    bool IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType, int, bool, bool) const;  // 0x00473550
    // in line only (console build name)
    void BroadcastReliable(const SumoNet::NetOutPacket &packet, int channel, SumoNet::NetReliable::PriorityType priority, SumoNet::NetPacketCallback onAck, void *ackData) { m_packetManager.BroadcastReliable(packet, channel, priority, onAck, ackData); }
    typedef void (*InitialisedCallback)(void *);
    SumoNet::NetMatchPeer *GetPeerInRound(SumoNet::NetId) const;  // 0x004728C0
    void OnGameLobbyJoinRequested(GameLobbyJoinRequested_t*);
    void BeginClientJoin();
    NetMatch();
    void Reset();
    static void HeartBeatCB(int channel, SumoNet::NetInPacket &packet, void *peer, void *data);
    // NetMatch();  // 0x00471480
    ~NetMatch();  // 0x00471920
    // Reset();  // 0x00471A90
    void Host(const SumoNet::NetMatchOptionsState&, const SumoNet::NetLocals&, int);  // 0x00471EE0
    void Join(const SumoNet::NetMatchId&, const SumoNet::NetLocals&, int);  // 0x004720B0
    void TransferHost(const SumoNet::NetMatchPeer*);  // 0x00472160
    const SumoNet::NetMatchPeer * FindNextMigrateHost() const;  // 0x00472180
    void PreUpdate();  // 0x004724B0
    void read_input();  // 0x00473E00
    void Update();  // 0x00472520
    bool IsBusy() const;  // 0x004726C0
    bool IsRunning() const;  // 0x004726E0 [callgraph3]
    bool IsError(bool) const;  // 0x00472700
    bool IsLan() const;  // 0x00472730
    bool IsHost() const;  // 0x00472740 [callgraph3]
    unsigned int GetRoundNum() const { return m_matchState.GetRoundNum(); }  // in line only (console build: NetMatch::GetRoundNum)
    SumoNet::NetMatchState * GetMatchState();  // 0x00472750
    const SumoNet::NetMatchSetupState * GetSetupState() const;  // 0x00472760 [callgraph3]
    SumoNet::NetMatchOptionsState * GetOptionsState();  // 0x00472770 [callgraph3]
    const SumoNet::NetLocals * GetLocals() const;  // 0x00472780 [callgraph2]
    const SumoNet::NetId * GetMyPeerId() const;  // 0x00472790
    SumoNet::NetMatchPeer * GetMyPeer();  // 0x004727A0 [callgraph3]
    SumoNet::NetMatchPeer * GetHostPeer();  // 0x004727B0
    SumoNet::NetMatchPeer * GetPeer(int);  // 0x004727C0 [callgraph2]
    SumoNet::NetMatchPeer * GetPeer(SumoNet::NetId);  // 0x004727E0
    SumoNet::NetMatchPeer * GetPeer(const SumoNet::NetAddr&);  // 0x00472820
    SumoNet::NetMatchPeer * GetPeerInRound(int) const;  // 0x00472890
    // GetPeerInRound(SumoNet::NetId) const;  // 0x004728C0
    int GetNumPeers() const;  // 0x00472920 [callgraph3]
    int GetPlayerNum(const SumoNet::NetMatchPeer*) const;  // 0x00472930
    int GetPublicNum(const SumoNet::NetMatchPeer*) const;  // 0x00472980
    int GetPublicSlots(const SumoNet::NetMatchPeer*) const;  // 0x004729E0
    bool PeerHasHigherMigrateAuthority(const SumoNet::NetMatchPeer*) const;  // 0x00472260
    void AddRecentPlayer(const SumoNet::NetOnlineId&);  // 0x00473270
    int GetAverageRank() const;  // 0x00472A60
    SumoNet::NetMatchPlayer * GetPlayer(SumoNet::NetId);  // 0x00472AD0
    SumoNet::NetMatchPeer * AddPeer();  // 0x00472B40
    void RemovePeer(SumoNet::NetMatchPeer*);  // 0x00472C80
    void SetLocalCharacter(int, const SumoNet::NetCharacter&);  // 0x00473140
    unsigned int GetLocalCharacterNetworkId(int);  // 0x004731C0
    void ResetLocalCharacter(int);  // 0x00473200
    void SetCharRoster(const void*, unsigned int, int);  // 0x00473300
    void SetRosterMaxComs(int);  // 0x00473340
    void CompleteRoster();  // 0x00473350
    // InitChannel(SumoNet::NetPacketManager::DeliveryType, int, bool, bool);  // 0x004733E0
    // RegisterCallback(SumoNet::NetPacketManager::DeliveryType, int, void (int, SumoNet::NetInPacket&, void*, void*)*, void*);  // 0x00473410
    // UnregisterCallback(SumoNet::NetPacketManager::DeliveryType, int);  // 0x00473420
    // ReliableSend(const SumoNet::NetId&, const SumoNet::NetOutPacket&, int, int, void (int, SumoNet::NetInPacket&, void*, void*)*, void*);  // 0x00473440
    void UnreliableSend(const SumoNet::NetId&, const SumoNet::NetOutPacket&, int, SumoNet::NetUnreliable::PriorityType, int);  // 0x004734B0
    // IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType, int, bool, bool) const;  // 0x00473550
    void RegisterInitialisedCallback(void*, void*);  // 0x00473590
    void Init(bool);  // 0x004735C0 [const]
    void Run();  // 0x004739E0
    bool split_input_packet(SumoNet::NetInCoalescePacket*, const SumoNet::NetAddr*, SumoNet::NetMatchPeer*);  // 0x00473A60
    void ReadPacket(const unsigned char*, unsigned int, SumoNet::NetAddr&);  // 0x00473CF0
    void NetWorkUpdate();  // 0x00473E80
    void UpdatePeers();  // 0x00472DE0
    bool CanStartRound() const;  // 0x00474280
    bool StartRound();  // 0x004743D0
    void EndRound();  // 0x00474450
    void OnHostChanged(SumoNet::NetMatchPeer*, bool);  // 0x00472350
    bool HasRoundStarted() const;  // 0x004744E0
    // WriteLobbyData(SumoNet::NetOutPacket&);  // 0x00474520
    void InitRankings();  // 0x004745F0
    static void PacketManagerSend(const SumoNet::NetOutPacket&, void*, void*);  // 0x00474620
    SumoNet::NetNotifications * GetNotifications();  // 0x00474690
    static void PeerJoinSyncCB(void*);  // 0x004746A0
    static void NewPeerCB(const SumoNet::NetAddr&, const SumoNet::NetId&, void*);  // 0x00474720
    void OnNewPeer(const SumoNet::NetAddr&, const SumoNet::NetId&);  // 0x00474740
    static void DeadPeerCB(const SumoNet::NetId&, void*);  // 0x004748D0
    void OnDeadPeer(const SumoNet::NetId&);  // 0x004748F0
    void SendAllPeerData(const SumoNet::NetMatchPeer*);  // 0x00474950
    static void PeerDataCB(int, SumoNet::NetInPacket&, void*, void*);  // 0x00474CA0
    static void LocalPeerDataChangedCB(const SumoNet::NetOutPacket&, void*);  // 0x00474CE0
    // OnGameLobbyJoinRequested(GameLobbyJoinRequested_t*);  // 0x0047F020
    bool talk_to_host();  // 0x0047F070
    // BeginClientJoin();  // 0x0047F3F0
    bool client_got_packet(SumoNet::NetPacket::Type, SumoNet::NetInPacket&);  // 0x0047F470
    void UpdatePeerToPeerCheck();  // 0x0047F610
    bool talk_to_client(SumoNet::NetMatchPeer*);  // 0x0047F740
    void read_join_request(SumoNet::NetInPacket*, SumoNet::NetMatchPeer*);  // 0x0047F890
    bool IsBannedPeer(const SumoNet::NetAddr &address) const;  // in line only (console build name)
    void read_join_complete_data(SumoNet::NetInPacket*, SumoNet::NetMatchPeer*);  // 0x0047FA70
    bool host_got_packet(SumoNet::NetPacket::Type, SumoNet::NetInPacket&, SumoNet::NetMatchPeer*);  // 0x0047FAD0
    bool AreRankedPlayersReady();  // 0x00482050
    bool IsInitialised() const;  // 0x00484480
    int GetErrorCode() const;  // 0x00609E30

    StateType m_state; // +0x0
    int m_errorCode; // +0x4
    SumoNet::NetMatchPresence m_presence; // +0x8
    SumoNet::NetMatchRosterGenerator m_rosterGenerator; // +0x380
    SumoNet::NetLocals m_locals; // +0x3E0
    // Guessed: the names. The Wii U keeps the six bits in one word; VC10 starts a new unit at the type change.
    unsigned int m_lanEnabled : 1; // +0x4E8
    unsigned int m_lanInvited : 1;
    bool m_hostMine : 1; // +0x4EC: my peer hosts
    bool m_hostAssigned : 1;  // a host was set
    bool m_rosterComplete : 1;
    bool m_joinSynced : 1;  // my join is synchronised
    char m_unknown4ED[0x1];
    SumoNet::NetId m_pendingIds[13]; // +0x4EE
    char m_unknown508[0x2];
    SumoNet::NetId m_joinSyncIds[13]; // +0x50A
    unsigned char m_numJoinSyncIds; // +0x524
    unsigned char m_numPeers; // +0x525
    SumoNet::NetMatchPeer * m_pPeers[13]; // +0x528
    SumoNet::NetMatchPeer * m_pMyPeer; // +0x55C
    SumoNet::NetMatchPeer * m_pHostPeer; // +0x560
    SumoNet::NetMatchPeer m_peerSlots[13]; // +0x568
    SumoNet::NetSocket m_packetQueue; // +0x24168
    SumoNet::NetSocket * m_pSocket; // +0x2419C
    SumoNet::HostManager m_hostManager; // +0x241A0
    SumoNet::NetPacketFlowControl m_flowControl; // +0x24414
    SumoNet::NetPacketManager m_packetManager; // +0x24468
    unsigned long long m_recentMatches[10][2]; // +0x101A80
    unsigned char m_numRecentMatches; // +0x101B20
    unsigned char m_nextRecentMatch; // +0x101B21
    SumoNet::NetAddr m_bannedIds[10]; // +0x101B28
    unsigned char m_numBannedIds; // +0x101BC8
    unsigned char m_nextBannedId; // +0x101BC9
    SumoNet::NetPeerListState m_peerListState; // +0x101BD0
    SumoNet::NetMatchState m_matchState; // +0x101D28
    SumoNet::NetMatchSetupState m_setupState; // +0x101D34
    SumoNet::NetMatchOptionsState m_optionsState; // +0x101D5C
    SumoNet::NetNotifications m_notifications; // +0x101DAC
    InitialisedCallback m_pfnInitialised; // +0x102294
    void * m_pInitialisedData; // +0x102298
    unsigned int m_lastGoodTime; // +0x10229C
    unsigned int m_lastJoinRequest; // +0x1022A0
    CCallback<SumoNet::NetMatch, GameLobbyJoinRequested_t, false> m_lobbyJoinRequested; // +0x1022A4
};
}
