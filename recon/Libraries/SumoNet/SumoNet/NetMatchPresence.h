#pragma once
#include "steam_api.h"
#include "NetLocals.h"
#include "NetSocket.h"
#include "NetMigrateAck.h"
#include "NetSteamServer.h"
#include "NetSteamClient.h"
#include "NetSteamLobby.h"
#include "SumoNetMatchId.h"

namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetMatchPeer; }

namespace SumoNet {
class NetMatchPresence
{
public:
    // Guessed: the names (the old file-local consts). The presence in a match, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Hosting = 1, StateType_Joining = 2, StateType_Joined = 3, StateType_Migrating = 4, StateType_JoinFailed = 5, StateType_Error = 6, StateType_Refused = 7 };
    NetMatchPresence();  // 0x004780D0
    ~NetMatchPresence();  // 0x004781E0
    void Close();  // 0x004782E0
    void Host(SumoNet::NetMatch *, const SumoNet::NetLocals &, bool);  // 0x004783B0
    void Join(SumoNet::NetMatch *, const SumoNet::NetMatchId &, const SumoNet::NetLocals &, bool);  // 0x00478490
    void BecomeHost();  // 0x00478580
    void Update();  // 0x004785F0
    void OnMatchInitialised();  // in line only (console build name; in NetMatch::Init on PC)
    static void OnMigratePacket(int, SumoNet::NetInPacket &, void *, void *);  // 0x00478BE0
    void ReadMigratePacket(SumoNet::NetInPacket &, SumoNet::NetMatchPeer *);  // 0x00478C00
    void UpdateMigrate();  // 0x00478D00
    void SendMigrateResponse(SumoNet::NetMatchPeer *, unsigned char);  // 0x00478F10
    void SetMigrateAck(SumoNet::NetMatchPeer *, bool);  // 0x00479000
    void UpdateSteamServer();  // 0x00479060
    void UpdateLobbyData();  // 0x00479080
    void OnLobbyGameCreated(LobbyGameCreated_t *);
    bool IsError() const { return m_state == 6 || m_state == 7; }
    bool IsRunning() const { return m_state >= 3 && m_state < 6; }
    bool IsFailed() const { return m_state == 5; }
    bool IsHost() const { return m_hosting; }
    // NetMatchPresence();  // 0x004780D0
    // ~NetMatchPresence();  // 0x004781E0
    // Close();  // 0x004782E0
    // Host(SumoNet::NetMatch*, const SumoNet::NetLocals&, bool);  // 0x004783B0
    // Join(SumoNet::NetMatch*, const SumoNet::NetMatchId&, const SumoNet::NetLocals&, bool);  // 0x00478490
    // BecomeHost();  // 0x00478580
    // Update();  // 0x004785F0
    // OnMigratePacket(int, SumoNet::NetInPacket&, void*, void*) static;  // 0x00478BE0
    // ReadMigratePacket(SumoNet::NetInPacket&, SumoNet::NetMatchPeer*);  // 0x00478C00
    // UpdateMigrate();  // 0x00478D00
    // SendMigrateResponse(SumoNet::NetMatchPeer*, unsigned char);  // 0x00478F10
    // SetMigrateAck(SumoNet::NetMatchPeer*, bool);  // 0x00479000
    // UpdateSteamServer();  // 0x00479060
    // UpdateLobbyData();  // 0x00479080

    StateType m_state; // +0x0
    SumoNet::NetMatch * m_pMatch; // +0x4
    SumoNet::NetLocals m_locals; // +0x8
    SumoNet::NetMatchId m_hostId; // +0x110
    unsigned char m_open; // +0x118
    SumoNet::NetSocket m_matchSocket; // +0x11C
    bool m_option; // +0x150
    bool m_hosting; // +0x151
    SumoNet::NetSocket m_serviceSocket; // +0x154
    SumoNet::NetMigrateAck m_migrateAcks[13]; // +0x188
    unsigned char m_migrateAckCount; // +0x1F0
    unsigned int m_migrateRequestTime; // +0x1F4
    unsigned char m_migrateTarget; // +0x1F8
    SumoNet::NetSteamServer m_server; // +0x1FC
    SumoNet::NetSteamClient m_client; // +0x2A8
    SumoNet::NetSteamLobby m_lobby; // +0x2E8
    unsigned int m_lobbyDataTime; // +0x360
    CCallback<SumoNet::NetMatchPresence, LobbyGameCreated_t, false> m_gameCreated; // +0x364
};
}
