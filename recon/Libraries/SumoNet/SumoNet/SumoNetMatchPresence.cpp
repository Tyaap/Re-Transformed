// How a match finds its peers on Steam. The host (state 1) creates a lobby, starts a Steam game
// server once it is in it, publishes the server in the lobby and connects its own client to it
// (state 2); a joining machine (state 2) enters the lobby and connects its client to the server the
// lobby names. Once the client is authorised the presence is joined (state 3): the host keeps the
// server and the lobby data ("lobbydata", the match's lobby data in base 64, every second) up to
// date, and a change of lobby owner makes its peer the match's host. Failures end in state 5 (the
// lobby or client failed while joining), 6 (an error) or 7 (the server refused the client).
// State 4 asks the peers whether the host may migrate: a request every 200 ms on the packet
// channel, each peer answering whether the target comes before its own peer.
// Two P2P sockets (channels 0xBEEF and 0xB00F) read packets while bit 0 of m_open is set.
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetAddr.h"
#include "NetInPacket.h"
#include "NetMatch.h"
#include "SumoNetMatchId.h"
#include "NetMatchOptionsState.h"
#include "NetMatchPeer.h"
#include "NetMatchPresence.h"
#include "NetOutPacket.h"
#include "SumoNetSizedOutPacket.h"
#include "SumoNetTime.h"
#include "steam_api.h"
#include "steam_gameserver.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "SumoNetSupport.h"
#include "SumoNetMatch.h"

class CSteamID;

namespace
{
	// NetSteamServer, NetSteamClient and NetSteamLobby states (see their files)

	// NetMatchPeer states
	// Guessed: the names.
	enum
	{
		kPeer_Joining = 2,
		kPeer_Joined = 3,
		kPeer_Leaving = 4,
		kPeer_Gone = 5
	};

	const unsigned char kOpenBit = 1;
	const unsigned short kMatchChannel = 0xBEEF;
	const unsigned short kServiceChannel = 0xB00F;
	const int kPacketChannel = 4;

	const int kMigrateChannel = 4;                  // the reliable channel of the migrate packets
	// the migrate packet's type. Guessed: the names.
	enum
	{
		kMigrate_Start = 0,
		kMigrate_Request = 1,
		kMigrate_Response = 2
	};
	const int kMigrate_TypeMax = 4;
	const int kMigrate_TargetMax = 0xFF;
	const unsigned int kMigrateRequestInterval = 200;
	const int kMigratePeerTimeout = 4000;
	const unsigned int kLobbyDataInterval = 1000;
	const int kLobbyMemberLimit = 10;

	const int kFreeSlotBits = 4;
	const int kPlayerCountBits = 4;
	const int kScoreBits = 16;
}

namespace SumoNet
{
	NetMatchPresence::NetMatchPresence()
		: m_gameCreated(this, &NetMatchPresence::OnLobbyGameCreated)
	{
		m_open &= ~kOpenBit;
		m_state = StateType_Idle;
		m_pMatch = 0;
	}

	NetMatchPresence::~NetMatchPresence()
	{
	}

	// the match is up: the migrate channel opened (when it is not yet) and listened on
	void NetMatchPresence::OnMatchInitialised()
	{
		if (m_pMatch != 0 && m_pMatch->IsInitialised())
		{
			if (!m_pMatch->IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType_Reliable, kMigrateChannel, true, false))
			{
				m_pMatch->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, kMigrateChannel, true, false);
			}
			m_pMatch->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, kMigrateChannel, &NetMatchPresence::OnHostMigrationPacket, this);
		}
	}

	// everything shut: the sockets, the lobby, the client and the game server
	void NetMatchPresence::Reset()
	{
		m_locals.m_count = 0;
		m_open &= ~kOpenBit;
		m_matchSocket.Clear();
		m_serviceSocket.Clear();
		m_lobby.Leave();
		m_lobby.m_pMatch = 0;
		m_lobby.m_state = NetSteamLobby::StateType_Idle;
		m_client.Disconnect();
		m_client.m_state = NetSteamClient::StateType_Idle;
		m_client.m_ticket = 0;
		if (m_server.m_state != NetSteamServer::StateType_Off)
		{
			SteamGameServer()->EnableHeartbeats(false);
			SteamGameServer()->LogOff();
			SteamGameServer_Shutdown();
			m_server.m_state = NetSteamServer::StateType_Off;
		}
		m_server.m_pMatch = 0;
		m_server.m_state = NetSteamServer::StateType_Off;
		m_state = StateType_Idle;
		m_pMatch = 0;
	}

	void NetMatchPresence::Host(SumoNet::NetMatch* match, const SumoNet::NetLocals& locals, bool option)
	{
		if (m_state == StateType_Idle && locals.GetNumLocals() != 0 && !locals.IsGuest(0))
		{
			m_locals = locals;
			m_pMatch = match;
			m_option = option;
			m_hosting = true;
			m_state = StateType_Hosting;
			m_open |= kOpenBit;
			m_matchSocket.Clear();
			m_matchSocket.m_channel = kMatchChannel;
			m_matchSocket.m_pOpen = &m_open;
			m_serviceSocket.Clear();
			m_serviceSocket.m_channel = kServiceChannel;
			m_serviceSocket.m_pOpen = &m_open;
			m_lobby.Create(m_pMatch);
			return;
		}
		RaceNetDebugPrintf("NetMatchPresence: Host error\n");
		m_state = StateType_Error;
		m_open &= ~kOpenBit;
		m_matchSocket.Clear();
		m_serviceSocket.Clear();
	}

	void NetMatchPresence::Join(SumoNet::NetMatch* match, const SumoNet::NetMatchId& id, const SumoNet::NetLocals& locals, bool option)
	{
		if (m_state == StateType_Idle && locals.GetNumLocals() != 0 && !locals.IsGuest(0))
		{
			m_locals = locals;
			m_pMatch = match;
			m_hostId = id;
			m_option = option;
			m_hosting = false;
			m_state = StateType_Joining;
			m_open |= kOpenBit;
			m_matchSocket.Clear();
			m_serviceSocket.Clear();
			m_lobby.Join(CSteamID(id.m_lobbyId));
			return;
		}
		RaceNetDebugPrintf("NetMatchPresence: Join error\n");
		m_state = StateType_Error;
		m_open &= ~kOpenBit;
		m_matchSocket.Clear();
		m_serviceSocket.Clear();
	}

	// this machine takes over as the host
	void NetMatchPresence::TransferHost()
	{
		m_open |= kOpenBit;
		m_matchSocket.Clear();
		m_matchSocket.m_channel = kMatchChannel;
		m_matchSocket.m_pOpen = &m_open;
		m_serviceSocket.Clear();
		m_serviceSocket.m_channel = kServiceChannel;
		m_serviceSocket.m_pOpen = &m_open;
		m_hosting = true;
		m_state = StateType_Hosting;
	}

	void NetMatchPresence::Update()
	{
		// a joined client whose lobby names another server follows it
		if (m_state == StateType_Joined && m_client.m_state != NetSteamClient::StateType_Failed && m_client.m_state != NetSteamClient::StateType_Refused
			&& m_client.m_state == NetSteamClient::StateType_Authorised && !m_hosting)
		{
			CSteamID server;
			SteamMatchmaking()->GetLobbyGameServer(CSteamID(m_lobby.m_lobbyId), 0, 0, &server);
			if (m_client.m_serverId != server.ConvertToUint64())
			{
				RaceNetDebugPrintf("Migrated????? From %016llx to %016llx\n", m_client.m_serverId, server.ConvertToUint64());
				m_hostId.m_lobbyId = server.ConvertToUint64();
				m_client.Connect(m_hostId.m_lobbyId);
				m_state = StateType_Joining;
			}
		}

		SteamGameServer_RunCallbacks();
		if (m_server.m_state == NetSteamServer::StateType_Connected)
		{
			m_server.ReceiveMessages();
		}
		m_client.ReceiveMessages();
		if (m_client.m_state == NetSteamClient::StateType_Refused)
		{
			m_state = StateType_Refused;
			m_open &= ~kOpenBit;
			m_matchSocket.Clear();
			m_serviceSocket.Clear();
			return;
		}

		const int lobbyState = m_lobby.m_state;
		if (lobbyState == NetSteamLobby::StateType_Failed
			|| ((m_server.m_state == NetSteamServer::StateType_Failed || m_client.IsFailed())
				&& (lobbyState == NetSteamLobby::StateType_Failed || m_client.IsFailed())))
		{
			if (m_state == StateType_Joining)
			{
				RaceNetDebugPrintf("Error here %d:%d\n", lobbyState == NetSteamLobby::StateType_Failed, m_client.IsFailed());
				m_state = StateType_JoinFailed;
			}
			else if (m_state != StateType_JoinFailed)
			{
				if (m_lobby.m_state != NetSteamLobby::StateType_Failed && m_lobby.m_state >= NetSteamLobby::StateType_InLobby)
				{
					CSteamID server;
					SteamMatchmaking()->GetLobbyGameServer(CSteamID(m_lobby.m_lobbyId), 0, 0, &server);
					RaceNetDebugPrintf("Lobby says server is %016llx\n", server.ConvertToUint64());
				}
				RaceNetDebugPrintf("Error here %d:%d:%d\n", m_lobby.m_state == NetSteamLobby::StateType_Failed,
					m_server.m_state == NetSteamServer::StateType_Failed, m_client.IsFailed());
				RaceNetDebugPrintf("Update - Join Failed\n");
				m_state = StateType_Error;
				m_open &= ~kOpenBit;
				m_matchSocket.Clear();
				m_serviceSocket.Clear();
			}
		}

		switch (m_state)
		{
		case StateType_Hosting:
			// in the lobby: start the server, then publish it and connect to it
			if (m_lobby.m_state != NetSteamLobby::StateType_Failed && m_lobby.m_state >= NetSteamLobby::StateType_InLobby)
			{
				if (m_server.m_state == NetSteamServer::StateType_Off)
				{
					m_server.Init(m_pMatch);
					return;
				}
				if (m_server.m_state != NetSteamServer::StateType_Failed && m_server.m_state >= NetSteamServer::StateType_Connected)
				{
					m_lobbyDataTime = SumoNet::GetNetTime();
					RaceNetDebugPrintf("New Server ID %016llx\n", NetSteamServer::GetSteamID());
					SteamMatchmaking()->SetLobbyGameServer(CSteamID(m_lobby.m_lobbyId), 0, 0, CSteamID(NetSteamServer::GetSteamID()));
					SteamMatchmaking()->SetLobbyMemberLimit(CSteamID(m_lobby.m_lobbyId), kLobbyMemberLimit);
					m_hostId.m_lobbyId = NetSteamServer::GetSteamID();
					m_client.Connect(m_hostId.m_lobbyId);
					m_hostId.m_lobbyId = m_client.m_ownerId;
					m_state = StateType_Joining;
					return;
				}
			}
			break;

		case StateType_Joining:
			// in the lobby: connect to the server it names and wait for the client to be authorised
			if (m_lobby.m_state != NetSteamLobby::StateType_Failed && m_lobby.m_state >= NetSteamLobby::StateType_InLobby)
			{
				if (m_client.IsAuthorised())
				{
					m_hostId.m_lobbyId = m_client.m_ownerId;
					m_state = StateType_Joined;
					return;
				}
				const int clientState = m_client.m_state;
				if ((clientState == NetSteamClient::StateType_Failed || clientState == NetSteamClient::StateType_Refused ||
					clientState == NetSteamClient::StateType_Authorised || clientState == NetSteamClient::StateType_Idle)
					&& !m_client.IsFailed())
				{
					CSteamID server;
					if (SteamMatchmaking()->GetLobbyGameServer(CSteamID(m_lobby.m_lobbyId), 0, 0, &server))
					{
						m_hostId.m_lobbyId = server.ConvertToUint64();
						RaceNetDebugPrintf("Attempting to join client to Lobby %016llx\n", m_hostId.m_lobbyId);
						m_client.Connect(m_hostId.m_lobbyId);
						return;
					}
					m_state = StateType_JoinFailed;
					return;
				}
				RaceNetDebugPrintf("Waiting for steam client....\n");
				return;
			}
			break;

		case StateType_Joined:
		{
			// the lobby's owner is the match's host
			const CSteamID owner = SteamMatchmaking()->GetLobbyOwner(CSteamID(m_lobby.m_lobbyId));
			SumoNet::NetMatch* const match = m_pMatch;
			if (match->m_pHostPeer != 0 && match->m_pHostPeer->m_address.m_id.m_steamId != owner.ConvertToUint64())  // not in the original: the test for no host
			{
				NetAddr address;
				address.m_valid = 1;
				address.m_id.m_steamId = owner.ConvertToUint64();
				NetMatchPeer* const peer = match->GetPeer(address);
				// not in the original: the test (an owner that is no peer of the match, still joining it, or nobody once Steam
				// has lost the lobby, does not become the host; the old host times out if no other owner comes)
				if (peer != 0)
				{
					RaceNetDebugPrintf("STEAM HOST MIGRATION!!!! (%016llx)\n", address.m_id.m_steamId);
					if (peer == match->m_pMyPeer)
					{
						RaceNetDebugPrintf("Im the host!\n");
						TransferHost();
					}
					match->OnHostChanged(peer, false);
				}
			}
			if (m_hosting)
			{
				UpdateSteamServer();
				UpdateLobbyData();
			}
			break;
		}

		case StateType_Migrating:
			if (m_hosting)
			{
				UpdateSteamServer();
				UpdateLobbyData();
			}
			UpdateMigrate();
			return;
		}
	}

	// the packet channel's callback (context: the presence)
	void NetMatchPresence::OnHostMigrationPacket(int, SumoNet::NetInPacket& packet, void* from, void* context)
	{
		static_cast<NetMatchPresence*>(context)->ReadMigratePacket(packet, static_cast<NetMatchPeer*>(from));
	}

	void NetMatchPresence::ReadMigratePacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer* from)
	{
		switch (packet.Read(0, kMigrate_TypeMax))
		{
		case kMigrate_Start:
			if (!m_hosting)
			{
				RaceNetDebugPrintf("All peers happy. Starting migrate host...\n");
			}
			break;

		case kMigrate_Request:
		{
			RaceNetDebugPrintf("Got migrate request from %d\n", from->m_id.m_uData >> 3);
			const int target = packet.Read(0, kMigrate_TargetMax);
			SendMigrateResponse(from, static_cast<unsigned char>(target));
			break;
		}

		case kMigrate_Response:
			SetMigrateAck(from, packet.ReadBool());
			break;
		}
	}

	// the host asks the peers (every 200 ms) and waits until every live peer has said yes
	void NetMatchPresence::UpdateMigrate()
	{
		const unsigned int now = SumoNet::GetNetTime();
		if (now - m_migrateRequestTime > kMigrateRequestInterval)
		{
			m_migrateRequestTime = now;
			NetSizedOutPacket<256> packet;
			packet.Write(kMigrate_Request, 0, kMigrate_TypeMax);
			packet.Write(m_migrateTarget, 0, kMigrate_TargetMax);
			RaceNetDebugPrintf("Sending migrate request...\n");
			m_pMatch->m_packetManager.BroadcastReliable(packet, kMigrateChannel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
		}

		for (int i = 0; i < m_pMatch->m_numPeers; ++i)
		{
			const NetMatchPeer* const peer = m_pMatch->m_pPeers[i];
			if ((peer->m_status == kPeer_Joining || peer->m_status == kPeer_Joined)
				&& !peer->m_flags.m_lobbyReturn && peer != m_pMatch->m_pMyPeer
				&& static_cast<int>(SumoNet::GetNetTime() - peer->m_lastHeard) < kMigratePeerTimeout)
			{
				bool accepted = false;
				for (unsigned int j = 0; j < m_migrateAckCount; ++j)
				{
					if (m_migrateAcks[j].m_pPeer == peer)
					{
						accepted = m_migrateAcks[j].m_accepted;
						break;
					}
				}
				if (!accepted)
				{
					return;
				}
			}
		}
		RaceNetDebugPrintf("All peers happy. Starting migrate host...\n");
	}

	// yes when the target is ours and the asking peer comes before our own
	void NetMatchPresence::SendMigrateResponse(SumoNet::NetMatchPeer* peer, unsigned char target)
	{
		const bool accept = target == m_migrateTarget && m_pMatch->PeerHasHigherMigrateAuthority(peer);
		NetSizedOutPacket<256> packet;
		packet.Write(kMigrate_Response, 0, kMigrate_TypeMax);
		packet.WriteBool(accept);
		RaceNetDebugPrintf("Sending request response of %s\n", accept ? "yes" : "no");
		m_pMatch->ReliableSend(peer->m_id, packet, kPacketChannel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
	}

	void NetMatchPresence::SetMigrateAck(SumoNet::NetMatchPeer* peer, bool accepted)
	{
		const unsigned char count = m_migrateAckCount;
		for (unsigned char i = 0; i < m_migrateAckCount; ++i)
		{
			if (m_migrateAcks[i].m_pPeer == peer)
			{
				m_migrateAcks[i].m_accepted = accepted;
				return;
			}
		}
		NetMigrateAck& ack = m_migrateAcks[count];
		m_migrateAckCount = count + 1;
		ack.m_accepted = accepted;
		ack.m_pPeer = peer;
	}

	void NetMatchPresence::UpdateSteamServer()
	{
		if (m_server.m_state != NetSteamServer::StateType_Failed && m_server.m_state >= NetSteamServer::StateType_Connected)
		{
			m_server.Update();
		}
	}

	// the match's lobby data, in base 64, as the lobby's "lobbydata" (at most once a second)
	void NetMatchPresence::UpdateLobbyData()
	{
		if (SumoNet::GetNetTime() - m_lobbyDataTime > kLobbyDataInterval)
		{
			m_lobbyDataTime = SumoNet::GetNetTime();
			NetSizedOutPacket<256> packet;
			m_pMatch->WriteQosPacket(packet);
			const unsigned int bits = static_cast<unsigned int>(packet.m_bitPos);
			char* const encoded = SumoNet_Base64Encode(packet.m_pData, (bits >> 3) + ((bits & 7) != 0));
			SteamMatchmaking()->SetLobbyData(CSteamID(m_lobby.m_lobbyId), "lobbydata", encoded);
			MemFree(encoded);
		}
	}

	void NetMatchPresence::OnLobbyGameCreated(LobbyGameCreated_t*)
	{
	}

	// the free public slots (4 bits), the players of the peers still in the match (4 bits) and their
	// average score (16 bits), after the match options
	void NetMatch::WriteQosPacket(SumoNet::NetOutPacket& packet)
	{
		const int freeSlots = GetPublicSlots(0);
		int players = 0;
		for (int i = 0; i < m_numPeers; ++i)
		{
			const NetMatchPeer* const peer = m_pPeers[i];
			if (peer != 0 && peer->m_status != kPeer_Leaving && peer->m_status != kPeer_Gone)
			{
				players += peer->m_numPlayers;
			}
		}
		const int score = GetAverageRank();
		GetOptionsState()->Write(packet);
		packet.Write(freeSlots, kFreeSlotBits);
		packet.Write(players, kPlayerCountBits);
		packet.Write(score, kScoreBits);
	}
}
