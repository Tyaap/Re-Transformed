#include "SlMemory/Common/SlMemory.h"
#include "NetParty.h"
#include "SumoNetTime.h"
#include "SumoNetSizedOutPacket.h"
#include "NetPartyPeer.h"
#include "NetPartyPlayer.h"
#include "SumoNetPartyState.h"
#include "BitPacker.h"
#include "NetInPacket.h"
#include "NetEvents.h"
#include "NetManager.h"
#include "NetMatch.h"
#include "steam_api.h"
#include <string.h>
#include "SumoNetCoalescePacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSupport.h"

class CSteamID;

namespace SumoNet
{
	NetParty::NetParty()
	{
		m_numPeers = 0;
		m_pMyPeer = 0;
		m_pHostPeer = 0;
		m_host = 0;
	}

	NetParty::~NetParty()
	{
	}

// Our players' names go to a peer that has just joined (message 3 on the party channel).
	void NetParty::SendPeerData(const SumoNet::NetPartyPeer* to)
	{
		SumoNet::NetSizedOutPacket<256> packet;
		m_pMyPeer->WritePeerData(SumoNet::NetPartyPeer::kPeerData_All, packet);
		if (to != m_pMyPeer)
		{
			m_packetManager.ReliableSend(to, packet, 0x14, static_cast<SumoNet::NetReliable::PriorityType>(1), 0, 0);
		}
	}

// a peer with the address and id announced itself: the host only knows its own slots; anyone else
// takes a new slot for an address which is neither the host's nor its own
	void NetParty::OnNewPeer(const SumoNet::NetAddr& addr, const int& id)
	{
		SumoNet::NetPartyPeer* peer;
		if (m_host != 0)
		{
			peer = GetPeer(addr);
			if (peer == 0)
			{
				return;
			}
			if (peer != m_pHostPeer)
			{
				peer->m_id = id;
				m_packetManager.RegisterPeer(peer);
			}
		}
		else if (m_pHostPeer->m_addr == addr)
		{
			peer = m_pHostPeer;
			peer->m_id = id;
		}
		else if (m_pMyPeer->m_addr == addr)
		{
			peer = m_pMyPeer;
			peer->m_id = id;
		}
		else
		{
			peer = 0;
			if (m_numPeers < 4)
			{
				peer = &m_peerSlots[m_numPeers];
				++m_numPeers;
				peer->Reset();
				peer->ResetHeartBeatTime();
				peer->ResetIdleTime();
			}
			peer->m_addr = addr;
			peer->m_id = id;
			const bool changed = peer->m_active != SumoNet::NetPartyPeer::kStatus_Joined;
			peer->m_active = SumoNet::NetPartyPeer::kStatus_Joined;
			if (changed)
			{
				peer->StatusChanged();
			}
			m_packetManager.RegisterPeer(peer);
			m_flowControl.RegisterPeer(peer);
		}
		if (peer != m_pMyPeer)
		{
			RaceNetDebugPrintf("Sending my peer data...\n");
			SendPeerData(peer);
		}
	}

// The host removes the party's player of every peer that has gone (state 3) and tells everybody.
	void NetParty::UpdatePeers()
	{
		for (unsigned int i = 0; i < m_numPeers; ++i)
		{
			SumoNet::NetPartyPeer& peer = m_peerSlots[i];
			if (peer.m_active != SumoNet::NetPartyPeer::kStatus_Gone || m_host == 0)
			{
				continue;
			}
			SumoNet::NetPartyState& state = m_partyState;
			unsigned int index = 0;
			while (index < state.m_numPlayers && state.m_players[index].m_id != peer.m_id)
			{
				++index;
			}
			if (index == state.m_numPlayers)
			{
				continue;
			}
			state.RemovePlayerFromParty(peer.m_id);
			SumoNet::NetSizedOutPacket<256> packet;
			packet.Write(peer.m_id, 8);
			RaceNetDebugPrintf("Party State Changed: Remove Player.\n");
			state.m_pHostManager->StateChanged(SumoNet::NetPartyState::kSlot, SumoNet::NetPartyState::kProperty_Remove, &packet);
			state.m_onPlayerRemoved(peer.m_id, state.m_onPlayerRemovedData);
		}
	}

// A packet's sub-packets, in turn. Whoever it came from was heard just now; my own loopback's
// reliable part is dropped. The host takes join requests from anyone and join completions from a
// known peer; a client takes the join response; anyone answers pings from a known peer.
	void NetParty::ReadPacket(SumoNet::NetInCoalescePacket& packet, const SumoNet::NetAddr& sender)
	{
		SumoNet::NetPartyPeer* peer = GetPeer(sender);
		if (peer != 0)
		{
			peer->ResetIdleTime();
		}
		if (peer == m_pMyPeer)
		{
			packet.Discard();
		}
		int type;
		SumoNet::NetInPacket part;
		while (packet.RemovePacket(type, part))
		{
			switch (type)
			{
			case SumoNet::NetPacket::Type_PacketManager:
				if (peer != 0)
				{
					m_packetManager.Read(peer, part);
				}
				break;
			case SumoNet::NetPacket::Type_JoinRequest:
				if (m_host != 0)
				{
					RaceNetDebugPrintf("NetParty: Got join request.\n");
					if (peer == 0)
					{
						if (m_numPeers < 4)
						{
							peer = &m_peerSlots[m_numPeers];
							++m_numPeers;
							peer->Reset();
							peer->ResetHeartBeatTime();
							peer->ResetIdleTime();
						}
						if (peer == 0)
						{
							break;
						}
						peer->m_addr = sender;
						m_flowControl.RegisterPeer(peer);
					}
					if (m_partyState.m_numPlayers != 4 && peer->m_id == -1)
					{
						peer->m_id = ++m_nextPeerId;
					}
				}
				break;
			case SumoNet::NetPacket::Type_JoinAccepted:
				if (m_host == 0)
				{
					RaceNetDebugPrintf("NetParty: Got join response.\n");
					ReadPacket_JoinResponse(part, peer);
				}
				break;
			case SumoNet::NetPacket::Type_JoinData:
				if (m_host != 0)
				{
					RaceNetDebugPrintf("NetParty: Got join complete.\n");
					if (peer != 0 && peer->m_active == SumoNet::NetPartyPeer::kStatus_None)
					{
						peer->m_active = SumoNet::NetPartyPeer::kStatus_Joined;
						peer->StatusChanged();
						m_partyState.AddPlayer(peer->m_addr, peer->m_id);
						m_hostManager.SyncStates(peer);
					}
				}
				break;
			case SumoNet::NetPacket::Type_Ping:
				if (peer != 0)
				{
					ReadPacket_Ping(peer);
				}
				break;
			case SumoNet::NetPacket::Type_PingReply:
				if (peer != 0)
				{
					peer->m_visible = true;
				}
				break;
			}
		}
	}

// Every packet waiting on the party's socket: its two parts (reliable data, then the rest of the
// packet) split and handed on.
	void NetParty::ReadPackets()
	{
		unsigned char buffer[0x4B0];
		int size;
		SumoNet::NetAddr sender;
		while (m_socket.Receive(buffer, &size, &sender))
		{
			if (sender.m_valid != 0)
			{
				SumoNet::NetInCoalescePacket packet(buffer, size);
				ReadPacket(packet, sender);
				sender.m_valid = 0;
			}
		}
	}

// A live party: while nothing has failed and our peer is in it, the packet callbacks and the socket;
// otherwise the party has failed.
	void NetParty::Update()
	{
		const int state = m_state;
		if (state == StateType_Offline || state == StateType_Failed || state <= StateType_Starting)
		{
			return;
		}
		if (!m_packetManager.IsError() && m_pMyPeer != 0 && m_pMyPeer->m_active != SumoNet::NetPartyPeer::kStatus_Gone)
		{
			m_packetManager.UpdateCallbacks();
			ReadPackets();
			return;
		}
		m_state = StateType_Failed;
	}

// The party and the match: the host publishes the match it is searching with; a member with a published
// match raises the invite event for it, once.
	void NetParty::UpdatePartyMatch()
	{
		if (m_host == 0)
		{
			if (m_partyState.m_hasMatch != 0 && m_joinedPartyMatch == 0)
			{
				SumoNet::NetEvents* const events = SumoNet::g_NetManager.m_pEvents;
				if (events != 0)
				{
					m_joinedPartyMatch = 1;
					if (events->m_resetEvent == 0)
					{
						events->m_resetEvent = 3;
						events->m_inviteMaster = 0;
						events->m_inviteMatchId.m_lobbyId = m_partyState.m_matchId.m_lobbyId;
					}
				}
			}
		}
		else
		{
			const SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
			if (match != 0 && match->IsRunning())
			{
				m_partyState.SetMatch(match->m_presence.m_hostId);
			}
		}
	}
}

namespace
{
	SumoNet::NetPartyPeer* NewPeer(SumoNet::NetParty* party, bool offline)
	{
		if (party->m_numPeers >= 4)
		{
			return 0;
		}
		SumoNet::NetPartyPeer* const peer = &party->m_peerSlots[party->m_numPeers++];
		peer->Reset();
		if (!offline)
		{
			peer->ResetHeartBeatTime();
			peer->ResetIdleTime();
		}
		return peer;
	}
}

namespace SumoNet
{
// The party set up: my peer with the locals and my data's callback. Offline that is all,
// I am the host. Otherwise my Steam id, the socket, flow control, packet manager and channels, the
// party state's callbacks and the host peer: the presence's host when joining, else me with the
// first peer id. The host manager then syncs the party state, and a host adds itself as a player.
	void NetParty::Init(bool joining)
	{
		const bool offline = m_state == StateType_Offline;
		m_pMyPeer = NewPeer(this, offline);
		m_pMyPeer->SetupLocals(m_locals);
		m_pMyPeer->m_pDataChangedCallback = &LocalPeerDataChangedCB;
		m_pMyPeer->m_pDataChangedData = this;
		m_pMyPeer->m_visible = true;
		m_nextPeerId = -1;
		if (offline)
		{
			m_pHostPeer = m_pMyPeer;
			m_host = 1;
			return;
		}

		SumoNet::NetPartyPeer* const me = m_pMyPeer;
		const CSteamID steamId = SteamUser()->GetSteamID();
		SumoNet::NetAddr address;
		address.m_valid = 1;
		address.m_id.m_steamId = steamId.ConvertToUint64();
		me->m_addr = address;

		m_socket.m_channel = 0xBAAF;
		m_socket.m_pOpen = &m_presence.m_flags;
		m_flowControl.Init(0x3E80, 1, 5, 8, 0x400);

		SumoNet::NetPacketManager& packets = m_packetManager;
		packets.Init(&PacketManagerSend, this, &PacketHeaderSize);
		packets.InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, 1, true, false);
		packets.InitChannel(SumoNet::NetPacketManager::DeliveryType_Unreliable, 1, false, false);
		packets.RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Unreliable, 1, &HeartBeatCB, this);

		m_partyState.m_onPlayerAdded = &NewPeerCB;
		m_partyState.m_onPlayerAddedData = this;
		m_partyState.m_onPlayerRemoved = &PeerDeadCB;
		m_partyState.m_onPlayerRemovedData = this;

		if (joining)
		{
			m_host = 0;
			SumoNet::NetPartyPeer* const host = NewPeer(this, false);
			m_pHostPeer = host;
			host->m_addr.m_valid = 1;
			host->m_addr.m_id.m_steamId = m_presence.m_hostId;
			m_flowControl.RegisterPeer(m_pHostPeer);
		}
		else
		{
			const int id = ++m_nextPeerId;
			m_pHostPeer = m_pMyPeer;
			m_host = 1;
			m_pMyPeer->m_id = id;
			const int active = m_pMyPeer->m_active;
			m_pMyPeer->m_active = SumoNet::NetPartyPeer::kStatus_InParty;
			if (active != SumoNet::NetPartyPeer::kStatus_InParty)
			{
				m_pMyPeer->StatusChanged();
			}
			packets.RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, 1, &PeerDataCB, this);
		}

		m_hostManager.Init(&packets, joining, m_pHostPeer);
		m_hostManager.SetStateSlot(SumoNet::NetPartyState::kSlot, &m_partyState);
		m_hostManager.RegisterSyncStatesCallback(&PeerJoinSyncCB, this);
		if (m_host != 0)
		{
			m_partyState.AddPlayer(m_pHostPeer->m_addr, m_pHostPeer->m_id);
		}
	}

	void NetParty::PartyUpdate()
	{
		SumoNet::NetPacketFlowControl& flow = m_flowControl;
		flow.Update();
		UpdatePeers();
		for (SumoNet::NetPartyPeer* peer = static_cast<SumoNet::NetPartyPeer*>(flow.GetNextPeer()); peer != 0;
			peer = static_cast<SumoNet::NetPartyPeer*>(flow.GetNextPeer()))
		{
			if (m_host == 0)
			{
				if (peer == m_pHostPeer)
				{
					const int status = m_pMyPeer->GetStatus();
					if (status == 0)
					{
						RaceNetDebugPrintf("NetParty: Sending join request.\n");
						SumoNet::NetSizedOutPacket<256> packet;
						peer->SendPacket(1, packet);
					}
					else if (status == 1 && !m_hostManager.IsSynced())
					{
						RaceNetDebugPrintf("NetParty: Sending join complete.\n");
						SumoNet::NetSizedOutPacket<256> packet;
						peer->SendPacket(3, packet);
					}
				}
			}
			else
			{
				if (peer->GetStatus() == SumoNet::NetPartyPeer::kStatus_None)
				{
					RaceNetDebugPrintf("NetParty: Sending join response.\n");
					SumoNet::NetSizedOutPacket<256> packet;
					peer->SendPacket(2, packet);
				}
				if (SumoNet::GetNetTime() - peer->m_idleTime >= 6000)
				{
					RaceNetDebugPrintf("Party peer timed out.\n");
					const int old = peer->m_active;
					peer->m_active = SumoNet::NetPartyPeer::kStatus_Gone;
					if (old != SumoNet::NetPartyPeer::kStatus_Gone)
					{
						peer->StatusChanged();
					}
				}
			}
			if (peer->m_outPacket.m_payload.m_bitPos != 0)
			{
				peer->ResetHeartBeatTime();
			}
			else if (SumoNet::GetNetTime() - peer->m_heartBeatTime >= 200)
			{
				SumoNet::NetSizedOutPacket<4> keepAlive;
				m_packetManager.UnreliableSend(peer, keepAlive, 1, SumoNet::NetUnreliable::PriorityType_Medium, 10);
				peer->ResetHeartBeatTime();
			}
			const int allowed = flow.GetPacketByteSize(0x1C);
			const unsigned int pending = peer->m_outPacket.m_payload.m_bitPos;
			unsigned int written;
			SumoNet::BitPacker::UnPackBits(&written, 16, peer->m_outPacket.m_header.m_pData, 0);
			const int bits = allowed * 8 + static_cast<int>((pending + 7) / 8 - written) * 8 - static_cast<int>(pending);
			if (bits > 0)
			{
				m_packetManager.Send(peer, bits);
			}
			peer->FlushPackets();
		}
	}

// The party's steps: set up, then its peers every frame. When I have joined (Joined,
// my status 1) a peer not yet visible is pinged and with all of them visible the session starts;
// my status 2 is running, and running keeps the match link. Without my peer, or with my peer lost,
// the party has failed.
	void NetParty::UpdateState()
	{
		const int state = m_state;
		if (state == StateType_Idle || state == StateType_Offline || state == StateType_Failed)
		{
			return;
		}
		m_presence.m_state = 4;
		if (state == StateType_Starting)
		{
			Init(m_creating == 0);
			m_state = StateType_Joining;
			return;
		}
		if (m_pMyPeer == 0 || m_pMyPeer->m_active == SumoNet::NetPartyPeer::kStatus_Gone)
		{
			m_state = StateType_Failed;
			return;
		}
		PartyUpdate();
		if (m_state == StateType_Joined && m_pMyPeer->m_active == SumoNet::NetPartyPeer::kStatus_Joined)
		{
			bool allVisible = true;
			for (unsigned int i = 0; i < m_numPeers; ++i)
			{
				if (!m_peerSlots[i].m_visible)
				{
					m_peerSlots[i].SendPing();
					allVisible = false;
				}
			}
			if (allVisible)
			{
				InParty();
			}
		}
		if (m_pMyPeer->m_active == SumoNet::NetPartyPeer::kStatus_InParty)
		{
			m_state = StateType_Running;
		}
		if (m_state == StateType_Running)
		{
			UpdatePartyMatch();
		}
	}

// The party emptied: every peer slot reset, the socket closed, the packet manager's peers gone,
// the host manager and the shared state as constructed, no peers and no host.
	void NetParty::Reset()
	{
		for (int i = 0; i < 4; ++i)
		{
			m_peerSlots[i].Reset();
		}
		m_socket.Clear();
		m_flowControl.m_bandwidth = 0;
		m_packetManager.Reset();

		m_hostManager.m_channel = 0;
		memset(m_hostManager.m_pStates, 0, sizeof(m_hostManager.m_pStates));
		m_hostManager.m_pPacketManager = 0;
		m_hostManager.m_syncStatesCallback = 0;
		m_hostManager.m_pSyncStatesData = 0;
		m_hostManager.m_bufferedSlot = -1;
		m_hostManager.m_bufferedCount = 0;
		m_hostManager.m_isHost = false;
		m_hostManager.m_synced = false;
		m_hostManager.m_error = false;
		m_hostManager.m_reregisterCallback = false;
		m_hostManager.m_pHostPeer = 0;

		m_partyState.m_numPlayers = 0;
		m_partyState.m_onPlayerAdded = 0;
		m_partyState.m_onPlayerAddedData = 0;
		m_partyState.m_onPlayerRemoved = 0;
		m_partyState.m_onPlayerRemovedData = 0;
		for (int i = 0; i <SumoNet::NetPartyState::MAX_PLAYERS; ++i)
		{
			m_partyState.m_players[i].m_address.m_valid = 0;
			m_partyState.m_players[i].m_id = -1;
		}
		m_partyState.m_hasMatch = 0;

		m_numPeers = 0;
		m_pMyPeer = 0;
		m_pHostPeer = 0;
		m_state = StateType_Idle;
		m_host = 0;
		m_joinedPartyMatch = 0;
	}

// The host's answer to our join request (from a known peer): my peer, still waiting, joins (1), the
// host peer becomes active (2) and its packets are handled; a repeated answer is dropped.
	void NetParty::ReadPacket_JoinResponse(SumoNet::NetInPacket& packet, SumoNet::NetPartyPeer* peer)
	{
		if (peer == 0)
		{
			return;
		}
		if (m_pMyPeer->GetStatus() == SumoNet::NetPartyPeer::kStatus_None)
		{
			m_pMyPeer->SetStatus(SumoNet::NetPartyPeer::kStatus_Joined);
			m_pHostPeer->SetStatus(SumoNet::NetPartyPeer::kStatus_InParty);
			m_packetManager.RegisterPeer(m_pHostPeer);
		}
		else
		{
			packet.Discard();
		}
	}

// A ping from a peer: answered with an empty packet of type 8.
	void NetParty::ReadPacket_Ping(SumoNet::NetPartyPeer* peer)
	{
		RaceNetDebugPrintf("Sending ping ack...\n");
		SumoNet::NetSizedOutPacket<256> packet;
		peer->SendPacket(8, packet);
	}

// in the party (the party in EDI): my peer active (2), packets of type 1 on channel 0 handled
	void NetParty::InParty()
	{
		SumoNet::NetPartyPeer* const myPeer = m_pMyPeer;
		const int previous = myPeer->m_active;
		myPeer->m_active = SumoNet::NetPartyPeer::kStatus_InParty;
		if (previous != SumoNet::NetPartyPeer::kStatus_InParty)
		{
			myPeer->StatusChanged();
		}
		m_packetManager.RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, 1, &PeerDataCB, this);
	}

// a peer dropped: the flow control and the packet manager forget it, it is reset and stops being my
// peer or the host
	void NetParty::RemovePeer(SumoNet::NetPartyPeer* player)
	{
		m_flowControl.UnregisterPeer(player);
		RaceNetDebugPrintf("Removing Peer %08x (currently %d)\n", player, m_packetManager.m_peers.GetCount());
		SumoNet::NetPacketManager& packets = m_packetManager;
		const void* const key = player;
		int index;
		if (packets.m_peers.Find(key, index))
		{
			packets.m_peers.RemoveAt(index);
		}
		else
		{
			RaceNetDebugPrintf("NetPacketManager::UnregisterPeer warning: peer not found\n");
		}
		player->Reset();
		if (m_pMyPeer == player)
		{
			m_pMyPeer = 0;
		}
		--m_numPeers;
		if (m_pHostPeer == player)
		{
			m_pHostPeer = 0;
		}
	}

	void NetParty::NewPeerCB(const SumoNet::NetAddr& addr, const int& id, void* data)
	{
		static_cast<SumoNet::NetParty*>(data)->OnNewPeer(addr, id);
	}

// the peer with the id dropped (OnPeerDead)
	void NetParty::PeerDeadCB(const int& id, void* data)
	{
		SumoNet::NetParty* const party = static_cast<SumoNet::NetParty*>(data);
		for (unsigned int i = 0; i < party->m_numPeers; ++i)
		{
			SumoNet::NetPartyPeer* const peer = &party->m_peerSlots[i];
			if (peer->m_id == id)
			{
				party->RemovePeer(peer);
				return;
			}
		}
	}

// the peer with a valid address of the given Steam id (the address in EDI; the party in EAX)
	SumoNet::NetPartyPeer* NetParty::GetPeer(const SumoNet::NetAddr& addr)
	{
		for (unsigned int i = 0; i < m_numPeers; ++i)
		{
			SumoNet::NetPartyPeer* const peer = &m_peerSlots[i];
			if (peer->m_addr == addr)
			{
				return peer;
			}
		}
		return 0;
	}

// the host synced the joining peer's states (OnPeerJoinSync)
	void NetParty::PeerJoinSyncCB(void* data)
	{
		static_cast<SumoNet::NetParty*>(data)->m_state = SumoNet::NetParty::StateType_Joined;
	}

	void NetParty::PeerDataCB(int, SumoNet::NetInPacket& packet, void* data, void*)
	{
		static_cast<SumoNet::NetPartyPeer*>(data)->ReadPeerData(packet);
	}

// the packet manager's packets for a peer go into the peer's datagram (type 0)
	void NetParty::PacketManagerSend(const SumoNet::NetOutPacket& packet, void* peer, void*)
	{
		SumoNet::NetPartyPeer* const partyPeer = static_cast<SumoNet::NetPartyPeer*>(peer);
		partyPeer->SendPacket(0, packet);
	}

	int NetParty::PacketHeaderSize(int bits, void*)
	{
		return SumoNet::NetOutCoalescePacket::GetPacketHeaderSize(bits);
	}

// my peer's data changed: sent to every peer on channel 1
	void NetParty::LocalPeerDataChangedCB(const SumoNet::NetOutPacket& packet, void* party)
	{
		static_cast<SumoNet::NetParty*>(party)->m_packetManager.BroadcastReliable(packet, 1, SumoNet::NetReliable::PriorityType_Default, 0, 0);
	}

	void NetParty::HeartBeatCB(int, SumoNet::NetInPacket&, void*, void*)
	{
	}
}
