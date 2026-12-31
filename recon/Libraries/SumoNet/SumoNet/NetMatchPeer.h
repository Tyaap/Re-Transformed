#pragma once
#include "SumoNetMatchPeerBits.h"
#include "NetId.h"
#include "SumoNetAddr.h"
#include "SumoNetCoalescePacket.h"
#include "NetMatchPlayer.h"
#include "SumoNetVoicePeer.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"  // RaceNetDebugPrintf

namespace SumoNet { class NetOutCoalescePacket; }

namespace SumoNet
{
class NetMatchPeer
{
public:
	// the peer data properties PeerDataChanged / WritePeerData send, All for every one (Guessed: the names, from
	// the fields each writes)
	enum EPeerDataType
	{
		kProperty_Private = 0,
		kProperty_Players = 1,
		kProperty_Status = 2,
		kProperty_NumPlayers = 3,
		kProperty_Active = 4,
		kProperty_LobbyReturn = 5,
		kProperty_GameEnded = 6,
		kProperty_LobbyReady = 7,
		kProperty_Character = 8,
		kProperty_Vote = 9,
		kProperty_Score = 10,
		kProperty_Stickers = 11,
		kProperty_RankStats = 12,
		kProperty_UnlockedCharacters = 13,
		kProperty_All = 14
	};
	// m_status (Guessed: None and Joining; Waiting / Playing / Kicked / Gone as UpdateStatus, Kick, SendLeave)
	enum
	{
		kStatus_None = 0,
		kStatus_Joining = 1,
		kStatus_Waiting = 2,
		kStatus_Playing = 3,
		kStatus_Kicked = 4,
		kStatus_Gone = 5
	};
	// m_private: the join type (public or private slots). Guessed: the names.
	enum
	{
		kJoin_Public = 0,
		kJoin_Private = 1
	};
	typedef void (*DataChangedCallback)(const SumoNet::NetOutPacket&, void*);
	void WritePlayers(SumoNet::NetOutPacket* packet);  // 0x004771E0
	void WriteJoinFlags(SumoNet::NetOutPacket* packet) const;
	void ReadJoinFlags(SumoNet::NetInPacket* packet);
	void WritePeerData(int type, SumoNet::NetOutPacket* packet);  // 0x00476AF0
	void SetStatus(int status)
	{
		const bool changed = m_status != status;
		m_status = status;
		if (changed)
		{
			PeerDataChanged(kProperty_Status);
		}
	}
	void ResetPlayerCharacter(int player);  // 0x004775F0
	void SetPlayerCharacter(int player, const SumoNet::NetCharacter& character);  // 0x00477560
	void flush_packet();  // 0x00477410
	void ReadPlayers(SumoNet::NetInPacket& packet);  // 0x00477260
	void send_voice();  // 0x00477350
	void set_my_data();  // 0x004762B0
	// Guessed: the name (as NetPartyPeer).
	void SetDataChangedCallback(DataChangedCallback callback, void* data)
	{
		m_pfnDataChanged = callback;
		m_pDataChangedData = data;
	}
	void KickYou(int reason);  // 0x00476930
	void reset();  // 0x004760A0
	~NetMatchPeer();  // 0x00475ED0
	void UpdatePing();  // 0x004763F0
	void ReadPeerData(SumoNet::NetInPacket* packet);  // 0x00476DF0
	void KickMe();  // 0x00476820
	void send_packet(int type, const SumoNet::NetOutPacket* packet) { RaceNetDebugPrintf("Sending type %d to (%d) %016llx\n", type, m_id.m_uData,
		m_address.m_id.m_steamId); if (!m_outPacket.AddPacket(type,
		*packet)) { RaceNetDebugPrintf("NetMatchPeer::send_packet: warning packet flushed early\n"); flush_packet(); m_outPacket.AddPacket(type, *packet); } }
	NetMatchPeer();  // 0x00475DE0
	const SumoNet::NetId& GetId() const;  // 0x00475F20
	int GetIdleTime() const;  // 0x00475F30
	void ClearHeartBeatTime();
	void ClearIdleTime();
	int GetLatency() const;  // 0x00475F80
	static void RecvVoiceFlagsCallback(int, SumoNet::NetInPacket& packet, void* peer, void*);  // 0x00475FB0
	void SetId(SumoNet::NetId id);  // 0x004763C0
	void ReadPing(SumoNet::NetInPacket& packet);  // 0x00476560
	void ReadPingAck(SumoNet::NetInPacket& packet);  // 0x00476660
	void PeerDataChanged(int property);  // 0x00476A60
	int GetStatus() const;  // 0x00477520
	bool IsDying() const { return m_status == kStatus_Kicked || m_status == kStatus_Gone; }
	bool IsLocalPlaying() const { return m_status == kStatus_Playing && !m_flags.m_lobbyReturn; }
	void SetIsPlaying(bool playing)
	{
		const bool changed = m_flags.m_active != playing;
		m_flags.m_active = playing;
		if (changed)
		{
			PeerDataChanged(kProperty_Active);
		}
	}
	SumoNet::NetVoicePeer& GetVoice() { return m_voice; }
	void Update() {}
	int GetNumPlayers() const;  // 0x00477530
	SumoNet::NetMatchPlayer* GetPlayer(int index);  // 0x00477540
	void SetPlayerVote(int player, int vote);  // 0x00477650
	void ResetPlayerVote(int player);  // 0x004776D0
	int IncrementPlayerScore(int player, int amount);  // 0x00477710
	void SetPlayerRankStats(int player, unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e);  // 0x00477750
	void SetPlayerStickers(int player, int first, int second, int third);  // 0x004777C0
	void SetUnlockedCharacters(unsigned int characters);  // 0x00477830
	void SetLobbyReturnRequest(bool request);  // 0x00477860
	bool IsLobbyReturnRequested() const;  // 0x004778A0
	void SetGameEnded(bool ended);  // 0x004778B0
	bool IsGameEnded() const;  // 0x00477900
	void SetLobbyReady(bool ready);  // 0x00477910
	bool IsLobbyReady() const;  // 0x00477950

	unsigned int m_heartBeatTime; // +0x0
	unsigned int m_lastHeard; // +0x4
	unsigned int m_startAliveTime; // +0x8
	unsigned short m_latency; // +0xC
	int m_connectionState; // +0x10
	unsigned char m_goodPings; // +0x14
	unsigned int m_pingTimes[16]; // +0x18
	unsigned char m_pingIds[16]; // +0x58
	unsigned char m_pingIndex; // +0x68
	char m_unknown69[0x1];
	SumoNet::NetId m_id; // +0x6A
	SumoNet::NetOutCoalescePacket m_outPacket; // +0x6C
	char m_unknown53C[0x4];
	SumoNet::NetVoicePeer m_voice; // +0x540
	int m_private; // +0x25C8
	int m_status; // +0x25CC
	int m_numPlayers; // +0x25D0
	char m_unknown25D4[0x4];
	SumoNet::NetMatchPlayer m_players[4]; // +0x25D8
	unsigned int m_unlockedCharacters; // +0x2BD8
	DataChangedCallback m_pfnDataChanged; // +0x2BDC
	void* m_pDataChangedData; // +0x2BE0
	SumoNet::NetAddr m_address; // +0x2BE8
	SumoNet::NetMatchPeerFlags m_flags; // +0x2BF8
	char m_pad2BF9[0x3];
	char m_unknown2BFC[0x4]; // up to the class size 0x2C00
};
}
