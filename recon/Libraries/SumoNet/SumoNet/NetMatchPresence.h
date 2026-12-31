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

namespace SumoNet
{
class NetMatchPresence
{
public:
	// Guessed: the names. The presence in a match, in m_state.
	enum StateType
	{
		StateType_Idle = 0,
		StateType_Hosting = 1,
		StateType_Joining = 2,
		StateType_Joined = 3,
		StateType_Migrating = 4,
		StateType_JoinFailed = 5,
		StateType_Error = 6,
		StateType_Refused = 7
	};
	NetMatchPresence();  // 0x004780D0
	~NetMatchPresence();  // 0x004781E0
	void Reset();  // 0x004782E0
	void Host(SumoNet::NetMatch* match, const SumoNet::NetLocals& locals, bool option);  // 0x004783B0
	void Join(SumoNet::NetMatch* match, const SumoNet::NetMatchId& id, const SumoNet::NetLocals& locals, bool option);  // 0x00478490
	void TransferHost();  // 0x00478580
	void Update();  // 0x004785F0
	void OnMatchInitialised();
	static void OnHostMigrationPacket(int, SumoNet::NetInPacket& packet, void* from, void* context);  // 0x00478BE0
	void ReadMigratePacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer* from);  // 0x00478C00
	void UpdateMigrate();  // 0x00478D00
	void SendMigrateResponse(SumoNet::NetMatchPeer* peer, unsigned char target);  // 0x00478F10
	void SetMigrateAck(SumoNet::NetMatchPeer* peer, bool accepted);  // 0x00479000
	void UpdateSteamServer();  // 0x00479060
	void UpdateLobbyData();  // 0x00479080
	void OnLobbyGameCreated(LobbyGameCreated_t*);
	bool IsError() const { return m_state == StateType_Error || m_state == StateType_Refused; }
	bool IsRunning() const { return m_state >= StateType_Joined && m_state < StateType_Error; }
	bool IsFailed() const { return m_state == StateType_JoinFailed; }
	bool IsHost() const { return m_hosting; }

	StateType m_state; // +0x0
	SumoNet::NetMatch* m_pMatch; // +0x4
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
