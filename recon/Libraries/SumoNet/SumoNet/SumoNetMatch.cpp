// The match: its state (0 none, 1 / 2 joining, 3 running, 4 and 5 failed; 5 is always an error, 4
// only when asked), the locals (each local's first byte picks a character slot, the network id in
// its upper seven bits), the peers (thirteen slots, the list of those in use, mine and the host),
// "LAN" (enabled, invited), "host" (mine, assigned, roster complete, join
// synchronised), the packet manager, the round counters of the match state (0xFF before the
// first) and the match, setup and options states. A peer is in the round while its status is 2 or
// 3 and it has not left (flag bit 2). The voice manager is SumoNet::g_NetManager.m_pVoice.
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetMatch.h"
#include "SumoNetAddr.h"
#include "NetMatch.h"
#include "NetParty.h"
#include "NetPeerListState.h"
#include "NetSocket.h"
#include "SumoNetTime.h"
#include "SumoNetCoalescePacket.h"
#include "NetId.h"
#include "HostManager.h"
#include "NetManager.h"
#include "SumoNetVoiceManager.h"
#include "SumoNetCharacter.h"
#include "NetOutPacket.h"
#include "NetMatchOptionsState.h"
#include "NetMatchSetupState.h"
#include "SumoNetSizedOutPacket.h"
#include "NetInPacket.h"
#include "BitPacker.h"
#include "NetEvents.h"
#include "SumoNetBoardsRankings.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SumoNetSupport.h"
#include "SumoNetMatchPeer.h"
#include "Libraries/Race/Source/NetUtilAppImpl.h"
#include <string.h>
#include <windows.h>
#include <steam_api.h>
#include <stdlib.h>

struct GameLobbyJoinRequested_t;

namespace
{
	const unsigned short kNetIdPeerMask = 0xFFF8;

	const int kPeerSlotCount = 13;

	const unsigned int kRecentSize = 16;
	const unsigned char kRecentMax = 10;

	const unsigned int kPacketBufferSize = 1200;

	const int kPeerDataType = 14;
}

unsigned long long SumoNet::g_uNetStartTime;  // 0x00E9A960
unsigned short g_SumoNet_NextPeerBase;  // 0x00E9A95C

namespace SumoNet
{
	bool NetMatch::IsRunning() const
	{
		const int state = m_state;
		if (state == StateType_Error || state == StateType_Failed)
		{
			return false;
		}
		return state == StateType_Running;
	}

	bool NetMatch::IsError(bool includeFailed) const
	{
		const int state = m_state;
		return state == StateType_Error || (state == StateType_Failed && includeFailed);
	}

	bool NetMatch::IsLan() const
	{
		return m_lanEnabled;
	}

	// the error code
	int NetMatch::GetErrorCode() const
	{
		return m_errorCode;
	}

	bool NetMatch::IsHost() const
	{
		return m_hostMine;
	}

	SumoNet::NetMatchState* NetMatch::GetMatchState()
	{
		return &m_matchState;
	}

	const SumoNet::NetMatchSetupState* NetMatch::GetSetupState() const
	{
		return &m_setupState;
	}

	SumoNet::NetMatchOptionsState* NetMatch::GetOptionsState()
	{
		return &m_optionsState;
	}

	const SumoNet::NetLocals* NetMatch::GetLocals() const
	{
		return &m_locals;
	}

	const SumoNet::NetId* NetMatch::GetMyPeerId() const
	{
		return &m_pMyPeer->m_id;
	}

	SumoNet::NetMatchPeer* NetMatch::GetMyPeer()
	{
		return m_pMyPeer;
	}

	SumoNet::NetMatchPeer* NetMatch::GetHostPeer()
	{
		return m_pHostPeer;
	}

	SumoNet::NetMatchPeer* NetMatch::GetPeer(int index)
	{
		return m_pPeers[index];
	}

	SumoNet::NetMatchPeer* NetMatch::GetPeerInRound(int index) const
	{
		SumoNet::NetMatchPeer* const peer = m_pPeers[index];
		const int state = peer->m_status;
		if ((state == SumoNet::NetMatchPeer::kStatus_Waiting || state == SumoNet::NetMatchPeer::kStatus_Playing) && !peer->m_flags.m_lobbyReturn)
		{
			return peer;
		}
		return 0;
	}

	int NetMatch::GetNumPeers() const
	{
		return m_numPeers;
	}

	unsigned int NetMatch::GetLocalCharacterNetworkId(int local)
	{
		if (!IsRunning() || local < 0)  // not in the original: the second test
		{
			return 0xFFFFFFFF;
		}
		// (the original took the player's pad index for its place in the list here)
		return static_cast<unsigned int>(m_locals.m_players[local].m_character.m_data) >> 1;
	}

	bool NetMatch::IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType type, int channel, bool, bool) const
	{
		return m_packetManager.IsInitialised(type, channel);
	}

	bool NetMatch::HasRoundStarted() const
	{
		if (!IsRunning())
		{
			return 0;
		}
		return m_matchState.IsNewRound();
	}

	bool NetMatch::IsInitialised() const
	{
		return m_state != StateType_Idle;
	}

	// Peers and players: a peer by network id (the id's low three bits name a local player and are
	// ignored), whether the match is still joining (states 1 and 2), the players on
	// the peers still in the match other than one (the public count only those not private), the
	// roster generator's setters and the one "initialised" callback (kept when one is set already).
	SumoNet::NetMatchPeer* NetMatch::GetPeer(SumoNet::NetId id)
	{
		for (unsigned int i = 0; i < m_numPeers; ++i)
		{
			SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer != 0 && peer->m_id.m_uData == (id.m_uData & kNetIdPeerMask))
			{
				return peer;
			}
		}
		return 0;
	}

	bool NetMatch::IsBusy() const
	{
		return m_state != StateType_Error && m_state != StateType_Failed && m_state > 0 && m_state < 3;
	}

	int NetMatch::GetPlayerNum(const SumoNet::NetMatchPeer* except) const
	{
		int players = 0;
		for (int i = 0; i < m_numPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer != except && peer->m_status != SumoNet::NetMatchPeer::kStatus_Kicked && peer->m_status != SumoNet::NetMatchPeer::kStatus_Gone)
			{
				players += peer->m_numPlayers;
			}
		}
		return players;
	}

	int NetMatch::GetPublicNum(const SumoNet::NetMatchPeer* except) const
	{
		int players = 0;
		for (int i = 0; i < m_numPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer != except && peer->m_status != SumoNet::NetMatchPeer::kStatus_Kicked && peer->m_status != SumoNet::NetMatchPeer::kStatus_Gone && peer->m_private == 0)
			{
				players += peer->m_numPlayers;
			}
		}
		return players;
	}

	void NetMatch::SetCharRoster(const void* roster, unsigned int size, int extra)
	{
		m_rosterGenerator.SetCharRoster(roster, size, extra);
	}

	void NetMatch::SetRosterMaxComs(int coms)
	{
		m_rosterGenerator.SetMaxComs(coms);
	}

	void NetMatch::RegisterInitialisedCallback(InitialisedCallback callback, void* data)
	{
		if (m_pfnInitialised == 0)
		{
			m_pfnInitialised = callback;
			m_pInitialisedData = data;
		}
	}

// GetPlayer: the player of an id: its peer's (the id without the low 3 bits) players by the low 3
// bits.

	SumoNet::NetMatchPlayer* NetMatch::GetPlayer(SumoNet::NetId id)
	{
		SumoNet::NetMatchPeer* const peer = GetPeer(id);
		if (peer == 0)
		{
			return 0;
		}
		const int player = id.m_uData & kUserNumMask;
		if (player >= peer->m_numPlayers)
		{
			return 0;
		}
		return &peer->m_players[player];
	}

	// a round that has not ended yet (the ended round, 0xFF for none, behind the current
	// round) ends: the match state's host manager sends the change, and a round state in the options
	// (bits 0x70000 of their last word) clears and is sent too.
	void NetMatch::EndRound()
	{
		if (m_matchState.IsNewRound())
		{
			m_matchState.EndRound();
			const bool roundState = m_optionsState.m_options.m_roundState != NetMatchOptionsState::RoundState_Idle;
			m_optionsState.m_options.m_roundState = NetMatchOptionsState::RoundState_Idle;
			if (roundState)
			{
				RaceNetDebugPrintf("Options State Changed: Round state = %d\n", 0);
				m_optionsState.m_pHostManager->StateChanged(SumoNet::NetMatchOptionsState::kSlot, SumoNet::NetMatchOptionsState::kProperty_RoundState, 0);
			}
		}
	}

	// the first of the match's peers that is connected (state 2 or 3), not
	// leaving (flag 4) and not the current host: my peer at once, any other only when heard from in
	// the last four seconds of the net clock; else none (and a debug line).
	const SumoNet::NetMatchPeer* NetMatch::FindNextMigrateHost() const
	{
		for (int i = 0; i < static_cast<int>(m_numPeers); ++i)
		{
			const SumoNet::NetMatchPeer* const player = m_pPeers[i];
			const int state = player->m_status;
			if ((state != SumoNet::NetMatchPeer::kStatus_Waiting && state != SumoNet::NetMatchPeer::kStatus_Playing) || player->m_flags.m_lobbyReturn || player == m_pHostPeer)
			{
				continue;
			}
			if (player == m_pMyPeer)
			{
				return player;
			}
			const int time = static_cast<int>(SumoNet::GetNetTime());
			if (time - static_cast<int>(player->m_lastHeard) < 4000)
			{
				return player;
			}
		}
		RaceNetDebugPrintf("Failed to find next host!\n");
		return 0;
	}
}

// the options state copied: the member-wise assignment (the host manager, the bit fields of the options member by member, the lobby name).
SumoNet::NetMatchOptionsState& SumoNet::NetMatchOptionsState::operator=(const SumoNet::NetMatchOptionsState& other)
{
	m_pHostManager = other.m_pHostManager;
	m_options.m_ranked = other.m_options.m_ranked;
	m_options.m_party = other.m_options.m_party;
	m_options.m_playerMax = other.m_options.m_playerMax;
	m_options.m_privateMax = other.m_options.m_privateMax;
	m_options.m_comMax = other.m_options.m_comMax;
	m_options.m_levelId = other.m_options.m_levelId;
	m_options.m_levelOptions = other.m_options.m_levelOptions;
	m_options.m_countDown = other.m_options.m_countDown;
	m_options.m_matchMode = other.m_options.m_matchMode;
	m_options.m_subMatchMode = other.m_options.m_subMatchMode;
	m_options.m_difficulty = other.m_options.m_difficulty;
	m_options.m_numRounds = other.m_options.m_numRounds;
	m_options.m_roundNum = other.m_options.m_roundNum;
	m_options.m_roundProgress = other.m_options.m_roundProgress;
	m_options.m_randomSeed = other.m_options.m_randomSeed;
	m_options.m_roundState = other.m_options.m_roundState;
	for (int i = 0; i < static_cast<int>(sizeof(m_lobbyName)); ++i)
	{
		m_lobbyName[i] = other.m_lobbyName[i];
	}
	return *this;
}

// a match hosted with the options and the locals (kFlag_ flags: LAN, the presence option passed on to
// the connection); only from no match and with usable locals
namespace SumoNet
{
	void NetMatch::Host(const SumoNet::NetMatchOptionsState& options, const SumoNet::NetLocals& locals, int flags)
	{
		if (m_state != StateType_Idle || locals.GetNumLocals() == 0 || locals.IsGuest(0))
		{
			RaceNetDebugPrintf("NetError: (%s)\n", "Host error.");
			if (m_presence.m_state == NetMatchPresence::StateType_Refused)
			{
				m_errorCode = 4;
			}
			m_state = StateType_Error;
			return;
		}
		if ((flags & kFlag_Lan) != 0)
		{
			m_lanEnabled = 1;
		}
		else
		{
			m_lanEnabled = 0;
		}
		const bool presenceOption = (flags & kFlag_PresenceOption) != 0;
		m_state = StateType_Starting;
		m_optionsState = options;
		m_hostAssigned = 1;
		m_rosterComplete = 0;
		memcpy(&m_locals, &locals, sizeof(m_locals));
		m_presence.Host(this, locals, presenceOption);
	}

	// a match joined (kFlag_ flags: LAN, invited, the presence option passed on)
	void NetMatch::Join(const SumoNet::NetMatchId& id, const SumoNet::NetLocals& locals, int flags)
	{
		if (m_state != StateType_Idle || locals.GetNumLocals() == 0 || locals.IsGuest(0))
		{
			RaceNetDebugPrintf("NetError: (%s)\n", "Join error.");
			if (m_presence.m_state == NetMatchPresence::StateType_Refused)
			{
				m_errorCode = 4;
			}
			m_state = StateType_Error;
			return;
		}
		if ((flags & kFlag_Lan) != 0)
		{
			m_lanEnabled = 1;
		}
		else
		{
			m_lanEnabled = 0;
		}
		const bool presenceOption = (flags & kFlag_PresenceOption) != 0;
		m_state = StateType_Starting;
		memcpy(&m_locals, &locals, sizeof(m_locals));
		if ((flags & kFlag_Invited) != 0)
		{
			m_lanInvited = 1;
		}
		m_presence.Join(this, id, locals, presenceOption);
	}

	// only the host hands the match over
	void NetMatch::TransferHost(const SumoNet::NetMatchPeer* peer)
	{
		if (m_hostMine)
		{
			m_presence.BecomeHost();
		}
	}
}

// whether the peer comes before this machine's first player in the peer order (true when there is no peer of mine);
// only peers in the round count
bool SumoNet::NetMatch::PeerHasHigherMigrateAuthority(const SumoNet::NetMatchPeer* candidate) const
{
	const SumoNet::NetMatchPeer* const myPeer = m_pMyPeer;
	if (myPeer == 0)
	{
		return true;
	}
	for (int i = 0; i < m_numPeers; ++i)
	{
		const SumoNet::NetMatchPeer* const mine = GetPeerInRound(myPeer->m_id);
		const SumoNet::NetMatchPeer* const peer = GetPeerInRound(i);
		if (mine != 0 && peer == mine)
		{
			return false;
		}
		if (peer != 0 && peer == candidate)
		{
			return true;
		}
	}
	return false;
}

// the peer becomes the host: the host bit is set when it is mine, the peer channel's callback is registered again for
// the new host, the host's time restarts, the next peer id base becomes the highest id in use (rounded down to 8), and
// a new host that is not playing ends the round
void SumoNet::NetMatch::OnHostChanged(SumoNet::NetMatchPeer* newHost, bool oldHostGone)
{
	RaceNetDebugPrintf("We have a new host! Peer %d\n", newHost->m_id.m_uData >> 3);
	RaceNetDebugPrintf("New host is %llu\n", newHost->m_address.m_id.m_steamId);
	if (oldHostGone)
	{
		m_pHostPeer->SetStatus(SumoNet::NetMatchPeer::kStatus_Gone);
	}
	m_pHostPeer = newHost;
	m_hostMine = m_pMyPeer == newHost;
	m_hostManager.OnHostChanged(m_hostMine, newHost);
	m_hostAssigned = 1;
	m_rosterComplete = 0;
	m_pHostPeer->ClearIdleTime();
	unsigned short highest = 0;
	for (unsigned int i = 0; i < m_numPeers; ++i)
	{
		const SumoNet::NetMatchPeer* const other = m_pPeers[i];
		if (other != 0 && other->m_id.m_uData > highest)
		{
			highest = other->m_id.m_uData;
		}
	}
	g_SumoNet_NextPeerBase = highest & kPeerIdMask;
	if (m_hostMine && m_pMyPeer->m_status != SumoNet::NetMatchPeer::kStatus_Playing)
	{
		EndRound();
	}
}

// before the frame's update, while joining or running (states 2, 3): a packet manager error or an
// invalid peer of mine fails the match; otherwise the packets are processed
namespace SumoNet
{
	void NetMatch::PreUpdate()
	{
		if (!(m_state != StateType_Error && m_state != StateType_Failed) || m_state <= 1 || m_state >= 4)
		{
			return;
		}
		if (m_packetManager.IsError())
		{
			SumoNetMatch_OnNetError(this, "Packet manager error.");
			return;
		}
		const SumoNet::NetMatchPeer* const myPeer = m_pMyPeer;
		if (myPeer == 0 || NetMatch_IsLeaving(myPeer))
		{
			SumoNetMatch_OnNetError(this, "My peer is invalid.");
			return;
		}
		m_packetManager.UpdateCallbacks();
		read_input();
	}

	void NetMatch::Update()
	{
		int state = m_state;
		if (!(state != StateType_Error && state != StateType_Failed) || state == StateType_Idle)
		{
			m_notifications.Update();
			return;
		}
		m_presence.Update();
		if (m_presence.IsError())
		{
			RaceNetDebugPrintf("NetError: (%s)\n", "Presence error.");
			if (m_presence.m_state == NetMatchPresence::StateType_Refused)
			{
				m_errorCode = 4;
			}
			m_state = StateType_Error;
		}
		else if (m_state == StateType_Starting)
		{
			if (m_presence.IsRunning())
			{
				Init(!m_presence.IsHost());
				m_state = StateType_Connecting;
			}
			else if (m_presence.IsFailed())
			{
				m_state = StateType_Failed;
			}
		}
		else if (m_state != StateType_Failed)
		{
			if (m_pMyPeer == 0 || NetMatch_IsLeaving(m_pMyPeer))
			{
				SumoNetMatch_OnNetError(this, "My peer is invalid.");
			}
			else if (m_pHostPeer == 0 || m_pHostPeer->m_status == SumoNet::NetMatchPeer::kStatus_Kicked)
			{
				SumoNetMatch_OnNetError(this, "Host is invalid.");
			}
			else
			{
				NetWorkUpdate();
				if (m_state == StateType_Connecting)
				{
					if (m_hostManager.IsError())
					{
						m_state = StateType_Failed;
					}
					else if (m_pMyPeer->m_status >= 2)
					{
						m_state = StateType_Running;
						InitRankings();
					}
				}
				else if (m_hostManager.IsError())
				{
					SumoNetMatch_OnNetError(this, "Host manager error.");
				}
			}
		}
		m_notifications.Update();
	}

	// the peer whose Steam id (when it has one) is the address's
	SumoNet::NetMatchPeer* NetMatch::GetPeer(const SumoNet::NetAddr& address)
	{
		for (int i = 0; i < m_numPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer->m_address == address)
			{
				return m_pPeers[i];
			}
		}
		return 0;
	}

	// the peer whose id is the machine part (bits 3 and up) of the id, if it is in the round
	SumoNet::NetMatchPeer* NetMatch::GetPeerInRound(SumoNet::NetId id) const
	{
		const unsigned short base = id.m_uData & kPeerIdMask;
		for (unsigned int i = 0; i < m_numPeers; ++i)
		{
			SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer != 0 && peer->m_id.m_uData == base)
			{
				const int state = peer->m_status;
				if ((state == SumoNet::NetMatchPeer::kStatus_Waiting || state == SumoNet::NetMatchPeer::kStatus_Playing) && !peer->m_flags.m_lobbyReturn)
				{
					return peer;
				}
				return 0;
			}
		}
		return 0;
	}
}

// the public player slots still free, not counting the peer's players: the slot options give the players (bits 2..5)
// and the private slots (bits 6..9); none while not joining or running
int SumoNet::NetMatch::GetPublicSlots(const SumoNet::NetMatchPeer* peer) const
{
	const int state = m_state;
	if (state != SumoNet::NetMatch::StateType_Connecting && state != SumoNet::NetMatch::StateType_Running)
	{
		return 0;
	}
	const int publicFree = static_cast<int>(m_optionsState.m_options.m_playerMax) - static_cast<int>(m_optionsState.m_options.m_privateMax)
		- GetPublicNum(peer);
	if (publicFree < 0)
	{
		return 0;
	}
	const int players = GetPlayerNum(peer);
	const int free = static_cast<int>(m_optionsState.m_options.m_playerMax) - players;
	if (publicFree < free)
	{
		return publicFree;
	}
	return free < 0 ? 0 : free;
}

// the average of every peer's players' non-zero ranks; 0 when there are none
namespace SumoNet
{
	int NetMatch::GetAverageRank() const
	{
		int count = 0;
		int total = 0;
		for (int i = 0; i < m_numPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			for (int j = 0; j < peer->m_numPlayers; ++j)
			{
				if (peer->m_players[j].m_rankStats[0] != 0)
				{
					++count;
					total += peer->m_players[j].m_rankStats[0];
				}
			}
		}
		return count > 0 ? total / count : 0;
	}

	// a free peer (one of the thirteen slots not in the peer list) reset, its three times set to now and appended to the
	// list; none when all are in use
	SumoNet::NetMatchPeer* NetMatch::AddPeer()
	{
		for (int slot = 0; slot < kPeerSlotCount; ++slot)
		{
			SumoNet::NetMatchPeer* const peer = &m_peerSlots[slot];
			const int count = m_numPeers;
			int i = 0;
			while (i < count && m_pPeers[i] != peer)
			{
				++i;
			}
			if (i != count)
			{
				continue;
			}
			peer->Reset();
			peer->ClearHeartBeatTime();
			peer->ClearIdleTime();
			peer->m_startAliveTime = SumoNet::GetNetTime();
			m_pPeers[count] = peer;
			m_numPeers = static_cast<unsigned char>(count + 1);
			return peer;
		}
		return 0;
	}

	// a peer dropped: the flow control and the packet manager forget it, it is reset, it stops being
	// my peer or the host, and the peer list closes up behind it
	void NetMatch::RemovePeer(SumoNet::NetMatchPeer* peer)
	{
		m_flowControl.UnregisterPeer(peer);
		RaceNetDebugPrintf("Removing Peer %08x (currently %d)\n", peer, m_packetManager.m_peers.GetCount());
		int index;
		if (m_packetManager.m_peers.Find(peer, index))
		{
			m_packetManager.m_peers.RemoveAt(index);
		}
		else
		{
			RaceNetDebugPrintf("NetPacketManager::UnregisterPeer warning: peer not found\n");
		}
		peer->Reset();
		if (m_pMyPeer == peer)
		{
			m_pMyPeer = 0;
		}
		if (m_pHostPeer == peer)
		{
			m_pHostPeer = 0;
		}
		for (int i = 0; i < m_numPeers; ++i)
		{
			if (m_pPeers[i] == peer)
			{
				for (; i < m_numPeers - 1; ++i)
				{
					m_pPeers[i] = m_pPeers[i + 1];
				}
				--m_numPeers;
				return;
			}
		}
	}
}

// a sort comparison of two peer pointers by id, wrapping at 16 bits; an id of 0 sorts last
int NetMatch_ComparePeerIds(const void* first, const void* second)
{
	const unsigned short a = (*static_cast<SumoNet::NetMatchPeer* const*>(first))->m_id.m_uData;
	const unsigned short b = (*static_cast<SumoNet::NetMatchPeer* const*>(second))->m_id.m_uData;
	if (a == 0)
	{
		if (b != 0)
		{
			return 1;
		}
	}
	else if (b == 0)
	{
		return -1;
	}
	int difference = static_cast<int>(a) - static_cast<int>(b);
	if (difference < -0x8000)
	{
		difference += 0x10000;
	}
	else if (difference > 0x8000)
	{
		difference -= 0x10000;
	}
	return difference;
}

// the peers' states for the frame: a dying peer leaves (the host takes it off the peer list, or out
// of the match when it is not listed); the others' players count their talk hold down and take their
// voice's microphone and talking; then my players', and my peer is heard from now
void SumoNet::NetMatch::UpdatePeers()
{
	for (int i = m_numPeers - 1; i >= 0; --i)
	{
		SumoNet::NetMatchPeer* const peer = m_pPeers[i];
		if (peer->IsDying())
		{
			if (m_hostMine)
			{
				if (m_peerListState.ContainsPeer(peer->GetId()))
				{
					m_peerListState.RemovePeer(peer->GetId());
				}
				else
				{
					RemovePeer(peer);
				}
			}
		}
		else
		{
			SumoNet::NetVoicePeer& voice = peer->GetVoice();
			peer->Update();
			for (int j = 0; j < peer->GetNumPlayers(); ++j)
			{
				SumoNet::NetMatchPlayer* const player = peer->GetPlayer(j);
				player->Update();
				if (voice.IsInitialised())
				{
					const bool microphone = voice.IsMicrophone(j);
					const bool talking = SumoNet::g_NetManager.GetVoiceManager()->IsTalking(0, player->GetOnlineId());
					player->SetMicrophone(microphone);
					if (talking)
					{
						player->SetTalking();
					}
				}
			}
		}
	}
	for (int j = 0; j < m_pMyPeer->GetNumPlayers(); ++j)
	{
		const bool microphone = SumoNet::g_NetManager.GetVoiceManager()->IsMicrophone(0, j);
		const bool talking = SumoNet::g_NetManager.GetVoiceManager()->IsTalking(0, j);
		m_pMyPeer->GetPlayer(j)->SetMicrophone(microphone);
		if (talking)
		{
			m_pMyPeer->GetPlayer(j)->SetTalking();
		}
	}
	m_pMyPeer->ClearHeartBeatTime();
	m_pMyPeer->ClearIdleTime();
	if (m_pMyPeer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Joining && m_joinSynced)
	{
		UpdatePeerToPeerCheck();
	}
}

// the connection watched: while any other peer in the round is still connected (its connection state not 5) the last
// good time is now; once every other peer has been lost for more than a second the match fails with "Bad connection!"
// (not for a host with two peers or fewer); a client tells the host first
void NetMatch_CheckConnection(SumoNet::NetMatch* self)
{
	const unsigned int count = self->m_numPeers;
	unsigned int lost = 0;
	for (int i = static_cast<int>(count) - 1; i >= 0; --i)
	{
		const SumoNet::NetMatchPeer* const peer = self->m_pPeers[i];
		if (peer != self->m_pMyPeer && (peer->m_status == SumoNet::NetMatchPeer::kStatus_Waiting ||
			peer->m_status == SumoNet::NetMatchPeer::kStatus_Playing) && peer->m_connectionState == 5)
		{
			++lost;
		}
	}
	if (lost >= count - 1)
	{
		if (SumoNet::GetNetTime() - self->m_lastGoodTime <= 1000)
		{
			return;
		}
	}
	else
	{
		self->m_lastGoodTime = SumoNet::GetNetTime();
		return;
	}
	const bool host = self->m_hostMine;
	if (host && self->m_numPeers <= 2)
	{
		return;
	}
	if (!host && self->m_pHostPeer != 0)
	{
		self->m_pHostPeer->SendLeave();
	}
	self->m_presence.Close();
	RaceNetDebugPrintf("NetError: (%s)\n", "Bad connection!");
	if (self->m_presence.m_state == SumoNet::NetMatchPresence::StateType_Refused)
	{
		self->m_errorCode = 4;
	}
	self->m_state = SumoNet::NetMatch::StateType_Error;
}

// a local's character set on every local sharing its character slot, then sent; only while running
namespace SumoNet
{
	void NetMatch::SetLocalCharacter(int local, const SumoNet::NetCharacter& character)
	{
		if (!IsRunning())
		{
			return;
		}
		const unsigned char slot = m_locals.m_players[local].m_padIndex;
		const int count = m_locals.m_count;
		for (int i = 0; i < count; ++i)
		{
			if (m_locals.m_players[i].m_padIndex == slot)
			{
				m_locals.m_players[i].m_character.m_data = character.m_data;
				break;
			}
		}
		m_pMyPeer->SetPlayerCharacter(local, character);
	}

	// a local's character cleared (its first byte) on every local sharing the slot, then sent
	void NetMatch::ResetLocalCharacter(int local)
	{
		if (!IsRunning() || local < 0)  // not in the original: the second test
		{
			return;
		}
		const unsigned char slot = m_locals.m_players[local].m_padIndex;
		const int count = m_locals.m_count;
		for (int i = 0; i < count; ++i)
		{
			if (m_locals.m_players[i].m_padIndex == slot)
			{
				m_locals.m_players[i].m_character.m_data = 0;
				break;
			}
		}
		m_pMyPeer->ResetPlayerCharacter(local);
	}
}

// a match id (16 bytes; compared by its first 8) remembered in the ring of the last ten unless it is already there
void SumoNet::NetMatch::AddRecentPlayer(const SumoNet::NetOnlineId& id)
{
	for (int i = 0; i < m_numRecentMatches; ++i)
	{
		if (m_recentMatches[i][0] == *reinterpret_cast<const unsigned long long*>(&id))
		{
			return;
		}
	}
	memcpy(m_recentMatches[m_nextRecentMatch], &id, kRecentSize);
	if (m_numRecentMatches != kRecentMax)
	{
		m_numRecentMatches += 1;
	}
	m_nextRecentMatch += 1;
	m_nextRecentMatch %= kRecentMax;
}

// the host, when no round is in progress, marks the roster complete (bit 2)
// and has the roster generator send it to the setup state in one buffer: the header,
// players, characters, options and slots
namespace SumoNet
{
	void NetMatch::CompleteRoster()
	{
		if (!m_hostMine)
		{
			return;
		}
		if (m_matchState.IsNewRound())
		{
			return;
		}
		m_rosterComplete = 1;
		SumoNet::NetMatchRosterGenerator* const generator = &m_rosterGenerator;
		generator->m_pMatch->m_hostManager.StartStateBuffer(SumoNet::NetMatchSetupState::kSlot);
		generator->ClearErroneousSlots(true);
		generator->ForceUnselectedHumans();
		generator->AddHumanPlayers();
		generator->AddComPlayers();
		generator->SortPlayers();
		generator->m_pMatch->m_hostManager.FlushStateBuffer(SumoNet::NetMatchSetupState::kSlot);
	}

	void NetMatch::InitChannel(SumoNet::NetPacketManager::DeliveryType type, int channel, bool reliable, bool ordered)
	{
		m_packetManager.InitChannel(type, channel, reliable, ordered);
	}

	void NetMatch::RegisterCallback(SumoNet::NetPacketManager::DeliveryType type, int channel, void (*callback)(int, SumoNet::NetInPacket&, void*, void*), void* data)
	{
		m_packetManager.RegisterCallback(type, channel, callback, data);
	}

	void NetMatch::UnregisterCallback(SumoNet::NetPacketManager::DeliveryType type, int channel)
	{
		m_packetManager.UnregisterCallback(type, channel);
	}

	// a packet sent reliably to the machine (bits 3 and up) of the id, when it is a peer
	void NetMatch::ReliableSend(const SumoNet::NetId& to, const SumoNet::NetOutPacket& packet, int channel, int priority,
		void (*onAck)(int, SumoNet::NetInPacket&, void*, void*), void* ackData)
	{
		SumoNet::NetMatchPeer* const peer = GetPeer(to);
		if (peer != 0)
		{
			m_packetManager.ReliableSend(peer, packet, channel, static_cast<SumoNet::NetReliable::PriorityType>(priority), onAck, ackData);
		}
	}

	// a packet sent unreliably to the machine (bits 3 and up) of the id, when it is a peer
	void NetMatch::UnreliableSend(const SumoNet::NetId& to, const SumoNet::NetOutPacket& packet, int channel,
		SumoNet::NetUnreliable::PriorityType priority, int lifetime)
	{
		SumoNet::NetMatchPeer* const peer = GetPeer(to);
		if (peer != 0)
		{
			m_packetManager.UnreliableSend(peer, packet, channel, priority, lifetime);
		}
	}

	// my peer enters the lobby (state 2; its data sent when that changed), the roster generator is set up (the match, its
	// setup state, the player maximum of the options) and the peer data callback is registered on reliable channel 1
	void NetMatch::Run()
	{
		SumoNet::NetMatchPeer* const myPeer = m_pMyPeer;
		myPeer->SetStatus(SumoNet::NetMatchPeer::kStatus_Waiting);
		const unsigned int players = m_optionsState.m_options.m_playerMax;
		m_rosterGenerator.Init(this, &m_setupState, players, players, 0, false);
		m_packetManager.RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, 1,
			&SumoNet::NetMatch::PeerDataCB, this);
	}

	// a round can start when the match runs, I am the host, and every peer is in the lobby (2), ready
	// (flag bit 1) and has only players the setup state knows; otherwise the reason is logged
	bool NetMatch::CanStartRound() const
	{
		if (!IsRunning())
		{
			RaceNetDebugPrintf("WARNING: Can't start round because match not running.\n");
			return false;
		}
		if (!m_hostMine)
		{
			RaceNetDebugPrintf("WARNING: Can't start round because I'm not host.\n");
			return false;
		}
		const SumoNet::NetMatchSetupState* const setup = &m_setupState;
		const int count = m_numPeers;
		for (int i = 0; i < count; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pPeers[i];
			if (peer->m_status != SumoNet::NetMatchPeer::kStatus_Waiting)
			{
				RaceNetDebugPrintf("WARNING: Can't start round because peer %d (NetId: %d) not in lobby.\n", i, peer->m_id.m_uData);
				return false;
			}
			if (!peer->m_flags.m_lobbyReady)
			{
				RaceNetDebugPrintf("WARNING: Can't start round because peer %d (NetId: %d) not ready.\n", i, peer->m_id.m_uData);
				return false;
			}
			const int players = peer->m_numPlayers;
			for (int j = 0; j < players; ++j)
			{
				int team;
				int slot;
				if (!setup->IsPlayer(peer->m_players[j].m_id, team, slot))
				{
					RaceNetDebugPrintf("WARNING: Can't start round because peer %d (NetId: %d) isn't a player.\n", i, peer->m_players[j].m_id.m_uData);
					return false;
				}
			}
		}
		return true;
	}

	// the next round started (the round counter moves on, the options state says the round runs, the
	// host manager is told), when one may start and the rounds are not behind
	bool NetMatch::StartRound()
	{
		if (!CanStartRound())
		{
			return false;
		}
		if (m_matchState.IsNewRound())
		{
			return false;
		}
		m_rosterComplete = 0;
		SumoNet::NetMatchOptionsState* const options = &m_optionsState;
		options->SetRoundProgress(0);
		options->SetRoundState(NetMatchOptionsState::RoundState_Started);
		m_matchState.StartRound();
		return true;
	}

	// a packet from a sender (a Steam address) split into its parts: a peer of the match has its
	// time refreshed and its voice part (when there is one) read; then the match reads the packet. A
	// packet the match cannot read gets its sender kicked by the host (or, for a client, the host told
	// that we leave).
	void NetMatch::ReadPacket(const unsigned char* data, unsigned int size, SumoNet::NetAddr& sender)
	{
		// the packet's two parts: game data, then voice
		SumoNet::NetInCoalescePacket packet(data, size);
		SumoNet::NetMatchPeer* peer = GetPeer(sender);
		if (peer == m_pMyPeer)
		{
			peer = 0;
		}
		else if (peer != 0)
		{
			peer->ClearIdleTime();
			SumoNet::NetInPacket voice;
			if (packet.GetVoicePacket(voice))
			{
				peer->m_voice.ReadVoice(voice);
			}
		}
		if (split_input_packet(&packet, &sender, peer))
		{
			return;
		}
		SumoNet::NetMatchPeer* const from = GetPeer(sender);
		if (from == 0)
		{
			return;
		}
		if (m_hostMine)
		{
			RaceNetDebugPrintf("net: NetMatch::ReadPacket() .. Error!\n");
			from->Kick(0);
		}
		else if (m_pHostPeer != 0)
		{
			m_pHostPeer->SendLeave();
		}
	}
}

// every packet waiting in the match's queue handed to the match
void SumoNet::NetMatch::read_input()
{
	unsigned char buffer[kPacketBufferSize];
	int size;
	SumoNet::NetAddr sender;
	while (m_packetQueue.Receive(buffer, &size, &sender))
	{
		if (sender.m_valid != 0)
		{
			SumoNet::g_NetManager.GetMatch()->ReadPacket(buffer, size, sender);
			sender.m_valid = 0;
		}
	}
}

// a packet's sub-packets handled in turn; false (and the rest of the packet dropped) at one that
// cannot be handled. Before my peer has joined (state 0), anything but types 2 and 5 from the host
// means the host thinks we are in: it is asked to kick us (type 4). Pings (7, 8) and acks (0) go to
// the peer; a client hands the host's packets to client_got_packet; the host takes join requests
// (1) from unknown senders and everything else from known peers.
namespace SumoNet
{
	bool NetMatch::split_input_packet(SumoNet::NetInCoalescePacket* packet, const SumoNet::NetAddr* sender, SumoNet::NetMatchPeer* peer)
	{
		int type;
		SumoNet::NetInPacket part;
		while (packet->RemovePacket(type, part))
		{
			if (m_pMyPeer == 0)  // not in the original: the test, after a packet that removed my peer
			{
				packet->Discard();
				return false;
			}
			if (m_pMyPeer->m_status == SumoNet::NetMatchPeer::kStatus_None && type != SumoNet::NetPacket::Type_JoinAccepted && type != SumoNet::NetPacket::Type_Kick)
			{
				SumoNet::NetMatchPeer* const host = m_pHostPeer;
				if (host != 0 && host->m_address == *sender)  // not in the original: the test for none
				{
					SumoNet::NetSizedOutPacket<4> request;
					RaceNetDebugPrintf("NetMatch warning: received a packet as if we are already joined, telling the host to kick me (Packet was %d)\n", type);
					host->send_packet(SumoNet::NetPacket::Type_Leave, &request);
					host->Flush();
				}
				continue;
			}
			if (type == SumoNet::NetPacket::Type_Ping)
			{
				if (peer != 0)
				{
					peer->ReceivePing(part);
				}
			}
			else if (type == SumoNet::NetPacket::Type_PingReply)
			{
				if (peer != 0)
				{
					peer->ReceivePingAck(part);
				}
			}
			else if (type == SumoNet::NetPacket::Type_PacketManager)
			{
				if (peer != 0)
				{
					m_packetManager.Read(peer, part);
				}
			}
			else if (!m_hostMine)
			{
				if (peer == m_pHostPeer
					&& !client_got_packet(static_cast<SumoNet::NetPacket::Type>(type), part))
				{
					packet->Discard();
					return false;
				}
			}
			else if (peer == 0)
			{
				if (type != SumoNet::NetPacket::Type_JoinRequest || !NetMatch_OnJoinRequest(this, &part, sender))
				{
					packet->Discard();
					return false;
				}
			}
			else if (!host_got_packet(static_cast<SumoNet::NetPacket::Type>(type), part, peer))
			{
				packet->Discard();
				return false;
			}
		}
		return true;
	}

	// the match set up once its connection is made (joining: a client of the lobby owner; otherwise
	// the host): my peer (my Steam id, the voice locals, the receive callback), the packet queue and
	// flow control, the packet manager and its channels (2, 1, 0 and the party's 4), the callbacks of
	// the rankings, boards and the match state sync, the host peer (the lobby owner, or me with a new
	// machine id) and the connection's links to the roster, match, options and setup states
	void NetMatch::Init(bool joining)
	{
		SumoNet::g_NetManager.m_pVoice->SetMatchLocals(m_locals);
		SumoNet::NetMatchPeer* const me = SumoNet::g_NetManager.GetMatch()->AddPeer();
		m_pMyPeer = me;
		me->m_address.m_id.m_steamId = SteamUser()->GetSteamID().ConvertToUint64();
		me->m_address.m_valid = 1;
		m_pMyPeer->m_private = SumoNet::g_NetManager.GetMatch()->m_lanInvited;
		NetMatchPeer_SetLocals(m_pMyPeer);
		m_pMyPeer->m_flags.m_active = false;
		m_pMyPeer->set_my_data();
		m_pMyPeer->SetDataChangedCallback(&SumoNet::NetMatch::LocalPeerDataChangedCB, this);

		m_packetQueue.m_channel = 1234;
		m_packetQueue.m_pOpen = &m_presence.m_open;
		m_flowControl.Init(0x3E800, 1, 5, 8, 1024);

		m_packetManager.Init(&PacketManagerSend, this, &SumoNet::NetParty::PacketHeaderSize);
		m_packetManager.InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, 2, true, false);
		m_packetManager.InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, 1, true, true);
		m_packetManager.InitChannel(SumoNet::NetPacketManager::DeliveryType_Unreliable, 1, false, false);
		m_packetManager.RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Unreliable, 1, &HeartBeatCB, this);
		m_peerListState.m_pfnPeerAdded = &NewPeerCB;
		m_peerListState.m_pPeerAddedContext = this;
		m_peerListState.m_pfnPeerRemoved = &DeadPeerCB;
		m_peerListState.m_pPeerRemovedContext = this;

		if (joining)
		{
			m_hostMine = 0;
			SumoNet::NetMatchPeer* const host = AddPeer();
			m_pHostPeer = host;
			host->m_address.m_valid = 1;
			host->m_address.m_id.m_steamId = m_presence.m_hostId.m_lobbyId;
			m_flowControl.RegisterPeer(m_pHostPeer);
		}
		else
		{
			m_hostMine = 1;
			m_pHostPeer = m_pMyPeer;
			do
			{
				g_SumoNet_NextPeerBase += 8;
			} while (g_SumoNet_NextPeerBase == 0);
			const unsigned short id = g_SumoNet_NextPeerBase;
			m_pMyPeer->m_id.m_uData = id;
			for (int i = 0; i < 4; ++i)
			{
				m_pMyPeer->m_players[i].m_id.m_uData = static_cast<unsigned short>(i | id);
			}
			Run();
		}

		m_hostManager.Init(&m_packetManager, joining, m_pHostPeer);
		m_hostManager.SetStateSlot(SumoNet::NetPeerListState::kSlot, &m_peerListState);
		m_hostManager.SetStateSlot(SumoNet::NetMatchState::kSlot, &m_matchState);
		m_hostManager.SetStateSlot(SumoNet::NetMatchOptionsState::kSlot, &m_optionsState);
		m_hostManager.SetStateSlot(SumoNet::NetMatchSetupState::kSlot, &m_setupState);
		m_hostManager.RegisterSyncStatesCallback(&PeerJoinSyncCB, this);
		if (m_hostMine)
		{
			SumoNet::NetMatchPeer* const hostPeer = m_pHostPeer;
			m_peerListState.AddPeer(hostPeer->m_id, hostPeer->m_address);
		}
		m_pSocket = &m_packetQueue;
		m_numRecentMatches = 0;
		m_nextRecentMatch = 0;
		const InitialisedCallback initialised = m_pfnInitialised;
		if (initialised != 0)
		{
			initialised(m_pInitialisedData);
		}
		m_presence.OnMatchInitialised();
		m_lastGoodTime = SumoNet::GetNetTime();
	}

	// the peers' traffic for the frame: the flow control and my players updated, peer states and the
	// connection checked, the host's state sync sent when due; then, round robin while the budget
	// lasts, each peer gets its time-outs checked, a keep-alive after 200 ms of silence, its queued
	// packets as far as the flow control allows (counting its voice parts), and a flush. The host
	// drops peers that stopped answering (state 4); a client only talks to its host while the host is
	// in order.
	void NetMatch::NetWorkUpdate()
	{
		m_flowControl.Update();
		m_pMyPeer->set_my_data();
		UpdatePeers();
		if (!m_matchState.GetLenientTimeouts())
		{
			NetMatch_CheckConnection(this);
		}
		if (m_hostAssigned && m_hostMine && !m_matchState.IsNewRound() && m_state == StateType_Running && !m_rosterComplete)
		{
			m_rosterGenerator.GenerateRoster(false);
		}
		for (SumoNet::NetMatchPeer* peer = static_cast<SumoNet::NetMatchPeer*>(m_flowControl.GetNextPeer()); peer != 0;
			peer = static_cast<SumoNet::NetMatchPeer*>(m_flowControl.GetNextPeer()))
		{
			if (m_hostMine)
			{
				if (!talk_to_client(peer))
				{
					peer->SetStatus(SumoNet::NetMatchPeer::kStatus_Kicked);
				}
			}
			else if (peer == m_pHostPeer && !talk_to_host())
			{
				continue;
			}
			if (peer->m_status != SumoNet::NetMatchPeer::kStatus_Kicked && peer->m_status != SumoNet::NetMatchPeer::kStatus_Gone &&
				peer->m_status != SumoNet::NetMatchPeer::kStatus_None)
			{
				peer->SendPing();
			}
			if (peer->m_status != SumoNet::NetMatchPeer::kStatus_Kicked && peer->m_status != SumoNet::NetMatchPeer::kStatus_Gone &&
				peer->m_status != SumoNet::NetMatchPeer::kStatus_None
				&& SumoNet::GetNetTime() - peer->m_heartBeatTime >= 200)
			{
				SumoNet::NetSizedOutPacket<4> keepAlive;
				m_packetManager.UnreliableSend(peer, keepAlive, 1, SumoNet::NetUnreliable::PriorityType_Medium, 10);
				peer->ClearHeartBeatTime();
			}
			int voiceBits = 0;
			if (peer->m_voice.m_numUsers != 0)
			{
				int bytes = 0;
				for (int i = 0; i < 4; ++i)
				{
					const unsigned short size = peer->m_voice.m_parts[i].m_numBytes;
					if (size != 0)
					{
						bytes += size + 2;
					}
				}
				voiceBits = bytes * 8;
			}
			const int allowed = m_flowControl.GetPacketByteSize((voiceBits + 7) / 8 + 28);
			const unsigned int pending = peer->m_outPacket.m_payload.m_bitPos;
			unsigned int written;
			SumoNet::BitPacker::UnPackBits(&written, 16, peer->m_outPacket.m_header.m_pData, 0);
			const int bits = allowed * 8 + static_cast<int>((pending + 7) / 8 - written) * 8 - static_cast<int>(pending);
			if (bits > 0)
			{
				m_packetManager.Send(peer, bits);
			}
			peer->flush_packet();
			if (peer->m_status == SumoNet::NetMatchPeer::kStatus_None || peer->m_outPacket.m_payload.m_bitPos != 0)
			{
				peer->ClearHeartBeatTime();
			}
			peer->Flush();
		}
	}

	// the packet manager's packets for a peer go into the peer's datagram (type 0), sent early to
	// make room when it is full
	void NetMatch::PacketManagerSend(const SumoNet::NetOutPacket& packet, void* peer, void*)
	{
		SumoNet::NetMatchPeer* const matchPeer = static_cast<SumoNet::NetMatchPeer*>(peer);
		if (matchPeer->m_status == SumoNet::NetMatchPeer::kStatus_None)
		{
			return;
		}
		matchPeer->send_packet(SumoNet::NetPacket::Type_PacketManager, &packet);
	}

	SumoNet::NetNotifications* NetMatch::GetNotifications()
	{
		return &m_notifications;
	}

	// my peer's join is synchronised: a joining peer (status 1) is marked so (m_joinSynced) and
	// the ids of the other peers are kept
	void NetMatch::PeerJoinSyncCB(void* data)
	{
		SumoNet::NetMatch* const match = static_cast<SumoNet::NetMatch*>(data);
		if (match->m_pMyPeer->m_status == SumoNet::NetMatchPeer::kStatus_Joining && !match->m_joinSynced)
		{
			match->m_joinSynced = 1;
		}
		for (unsigned int i = 0; i < match->m_numPeers; ++i)
		{
			if (match->m_pPeers[i] != match->m_pMyPeer)
			{
				match->m_joinSyncIds[match->m_numJoinSyncIds] = match->m_pPeers[i]->m_id;
				++match->m_numJoinSyncIds;
			}
		}
	}

	// my peer's data sent reliably to a peer that is not mine
	void NetMatch::SendAllPeerData(const SumoNet::NetMatchPeer* peer)
	{
		SumoNet::NetSizedOutPacket<512> packet;
		m_pMyPeer->WritePeerData(kPeerDataType, &packet);
		if (peer != m_pMyPeer)
		{
			m_packetManager.ReliableSend(peer, packet, 1, SumoNet::NetReliable::PriorityType_Default, 0, 0);
		}
	}

	// a peer added to the peer list: the host only gives the peer it already knows (by Steam id) its id and registers it
	// with the packet manager; a client matches the host or my peer by Steam id, else takes a new peer slot for it
	// (connecting, registered with the packet manager and the flow control). The peers are sorted by id again, and a new
	// peer other than mine gets my peer's data.
	void NetMatch::OnNewPeer(const SumoNet::NetAddr& address, const SumoNet::NetId& id)
	{
		SumoNet::NetMatchPeer* peer;
		if (m_hostMine)
		{
			peer = GetPeer(address);
			if (peer != 0 && peer != m_pHostPeer)
			{
				peer->SetId(id);
				m_packetManager.RegisterPeer(peer);
				RaceNetDebugPrintf("Host added peer %x\n", peer);
			}
		}
		else
		{
			peer = m_pHostPeer;
			if (peer->m_address == address)
			{
				peer->SetId(id);
			}
			else
			{
				peer = m_pMyPeer;
				if (peer->m_address == address)
				{
					peer->SetId(id);
				}
				else
				{
					peer = AddPeer();
					if (peer == 0)  // not in the original: the host's list can name more peers than there are slots
					{
						return;
					}
					peer->m_address.m_valid = address.m_valid;
					peer->m_address.m_id.m_steamId = address.m_id.m_steamId;
					peer->SetId(id);
					peer->SetStatus(SumoNet::NetMatchPeer::kStatus_Joining);
					m_packetManager.RegisterPeer(peer);
					m_flowControl.RegisterPeer(peer);
					RaceNetDebugPrintf("Add peer ot packet manager and flow control\n");
				}
			}
		}
		qsort(m_pPeers, m_numPeers, sizeof(m_pPeers[0]), &NetMatch_ComparePeerIds);
		if (peer != 0 && peer != m_pMyPeer)
		{
			SendAllPeerData(peer);
		}
	}

	// a peer removed from the peer list: its peer (by the id's machine part) dropped. Not in the original: my peer and the
	// host's (this machine dropped by the host) are only marked and stay until Update ends the match, as the
	// packet being read and the game use both without a test.
	void NetMatch::OnDeadPeer(const SumoNet::NetId& id)
	{
		SumoNet::NetMatchPeer* const peer = GetPeer(id);
		if (peer != 0 && (peer == m_pMyPeer || peer == m_pHostPeer))
		{
			peer->m_status = SumoNet::NetMatchPeer::kStatus_Kicked;
		}
		else if (peer != 0)
		{
			RemovePeer(peer);
		}
	}

	// The peer list callbacks (the peer list state's added / removed callbacks, set up by Init): a new
	// peer is matched to the host, to my peer or to a new peer slot, and the peers are kept sorted by
	// id; my peer's data goes to every new peer.
	void NetMatch::NewPeerCB(const SumoNet::NetAddr& address, const SumoNet::NetId& id, void* data)
	{
		static_cast<SumoNet::NetMatch*>(data)->OnNewPeer(address, id);
	}

	void NetMatch::DeadPeerCB(const SumoNet::NetId& id, void* data)
	{
		static_cast<SumoNet::NetMatch*>(data)->OnDeadPeer(id);
	}

	// Steam: the player accepted a lobby invite; the party master and the lobby go to the invite event
	void NetMatch::OnGameLobbyJoinRequested(GameLobbyJoinRequested_t* request)
	{
		RaceNetDebugPrintf("Wanted to join lobby : %uul", request->m_steamIDLobby.ConvertToUint64());
		SumoNet::NetEvents* const events = SumoNet::g_NetManager.m_pEvents;
		const unsigned long long lobby = request->m_steamIDLobby.ConvertToUint64();
		const unsigned char master = PartyManager_GetMasterMemberIfReady();
		if (events->m_resetEvent == 0)
		{
			events->m_resetEvent = 1;
			events->m_inviteMaster = master;
			events->m_inviteMatchId.m_lobbyId = lobby;
		}
	}

	// The first packet from the host: this machine is joining, the host's peer is in the match.
	void NetMatch::BeginClientJoin()
	{
		SumoNet::NetMatchPeer* const me = m_pMyPeer;
		if (me->m_status != SumoNet::NetMatchPeer::kStatus_None)
		{
			return;
		}
		m_lastJoinRequest = 0;
		me->SetStatus(SumoNet::NetMatchPeer::kStatus_Joining);
		SumoNet::NetMatchPeer* const host = m_pHostPeer;
		host->SetStatus(SumoNet::NetMatchPeer::kStatus_Waiting);
		m_packetManager.RegisterPeer(m_pHostPeer);
	}

	// A peer's data arrived for the first time: it is set up, listed and given the match's states.
	void NetMatch::read_join_complete_data(SumoNet::NetInPacket* packet, SumoNet::NetMatchPeer* peer)
	{
		if (peer->m_status == SumoNet::NetMatchPeer::kStatus_None)
		{
			peer->m_status = SumoNet::NetMatchPeer::kStatus_Joining;
			peer->PeerDataChanged(SumoNet::NetMatchPeer::kProperty_Status);
			peer->SetupPlayers(*packet);
			m_peerListState.AddPeer(peer->m_id, peer->m_address);
			m_hostManager.SyncStates(peer);
		}
	}

	// false when nothing came from the peer for 14 seconds (24 when the match is lenient); a peer that
	// has not got a status yet is sent an empty packet of type 2 to keep it alive
	bool NetMatch::talk_to_client(SumoNet::NetMatchPeer* peer)
	{
		const int timeout = m_matchState.GetLenientTimeouts() ? 24000 : 14000;
		if (static_cast<int>(SumoNet::GetNetTime()) - static_cast<int>(peer->m_lastHeard) >= timeout)
		{
			RaceNetDebugPrintf("net: client connection idle timeout for %d after %ds\n", peer->m_id.m_uData, timeout / 1000);
			return false;
		}
		if (peer->m_status == SumoNet::NetMatchPeer::kStatus_None)
		{
			SumoNet::NetSizedOutPacket<256> packet;
			peer->send_packet(SumoNet::NetPacket::Type_JoinAccepted, &packet);
		}
		return true;
	}

	NetMatch::~NetMatch()
	{
		SumoNet::g_NetManager.m_pVoice->ClearMatchLocals();
	}

	// A packet from the host, on a client: the join reply (2), being kicked out (5, the reason in 3 bits) or the host's
	// leaving (6). False for a type a client should not get, or once my peer or the host's has gone (peer status 4, 5).
	bool NetMatch::client_got_packet(SumoNet::NetPacket::Type type, SumoNet::NetInPacket& packet)
	{
		if (m_pMyPeer == 0 || m_pHostPeer == 0)  // not in the original: the test
		{
			return false;
		}
		const int myStatus = m_pMyPeer->m_status;
		if (myStatus == SumoNet::NetMatchPeer::kStatus_Kicked || myStatus == SumoNet::NetMatchPeer::kStatus_Gone)
		{
			return false;
		}
		const int hostStatus = m_pHostPeer->m_status;
		if (hostStatus == SumoNet::NetMatchPeer::kStatus_Kicked || hostStatus == SumoNet::NetMatchPeer::kStatus_Gone)
		{
			return false;
		}
		RaceNetDebugPrintf("CLIENT PACKET (%d)\n", type);
		switch (type)
		{
		case SumoNet::NetPacket::Type_JoinAccepted:
			BeginClientJoin();
			return true;
		case SumoNet::NetPacket::Type_Kick:
		{
			const int reason = packet.Read(3);
			if (IsRunning())
			{
				if (reason == 2)
				{
					RaceNetDebugPrintf("net: KICK_YOU_STARTED\n");
					m_errorCode = reason;
				}
				else if (reason == 3)
				{
					RaceNetDebugPrintf("net: KICK_YOU_HOST_KICK\n");
					m_errorCode = reason;
				}
				RaceNetDebugPrintf("net: host kicked me out of the session! (%d)\n", reason);
				SumoNet::NetMatchPeer* const host = m_pHostPeer;
				host->SetStatus(SumoNet::NetMatchPeer::kStatus_Kicked);
				SumoNetMatch_OnNetError(this, "Host kicked me.");
				return true;
			}
			if (reason == 1)
			{
				RaceNetDebugPrintf("net: ERROR_FULL\n");
				m_errorCode = reason;
			}
			m_state = StateType_Failed;
			return true;
		}
		case SumoNet::NetPacket::Type_HostLeaving:
		{
			SumoNet::NetId id;
			id.Read(&packet);
			RaceNetDebugPrintf("Got host left for peer %d...\n", id.m_uData >> 3);
			SumoNet::NetMatchPeer* const host = m_pHostPeer;
			if (id.m_uData == host->m_id.m_uData)
			{
				host->SetStatus(SumoNet::NetMatchPeer::kStatus_Gone);
			}
			return true;
		}
		default:
			RaceNetDebugPrintf("net: weird, client got unexpected message type %d\n", type);
			return false;
		}
	}

	// whether the address is on the ban list
	bool NetMatch::IsBannedPeer(const SumoNet::NetAddr& address) const
	{
		for (int i = 0; i < m_numBannedIds; ++i)
		{
			if (m_bannedIds[i] == address)
			{
				return true;
			}
		}
		return false;
	}

	// The host's side of joining: a request names how many players want in and whether as private
	// slots. A banned player or one the match cannot hold is kicked; otherwise the peer gets an id no
	// other peer has.
	void NetMatch::read_join_request(SumoNet::NetInPacket* packet, SumoNet::NetMatchPeer* peer)
	{
		enum
		{
			kKick_Banned = 0,
			kKick_NoFreeSlots = 1
		};
		peer->ReadJoinFlags(packet);
		if (SumoNet::g_NetManager.GetMatch()->IsBannedPeer(peer->m_address))
		{
			RaceNetDebugPrintf("net: a banned player is trying to join, this cannot be tolerated!\n");
			peer->Kick(kKick_Banned);
			return;
		}
		if (peer->m_id.m_uData != 0)
		{
			if (peer->m_status != SumoNet::NetMatchPeer::kStatus_None)
			{
				RaceNetDebugPrintf("NetMatch: Warning, received join request on a joined peer.\n");
			}
			return;
		}
		const int wanted = peer->m_numPlayers;
		const int players = GetPlayerNum(peer);
		const unsigned int maxPlayers = m_optionsState.m_options.m_playerMax;
		RaceNetDebugPrintf("Join game, type %d, %d,%d,%d\n", peer->m_private, GetPublicSlots(peer), maxPlayers, players);
		int freeSlots;
		switch (peer->m_private)
		{
		case SumoNet::NetMatchPeer::kJoin_Public:
			freeSlots = GetPublicSlots(peer);
			break;
		case SumoNet::NetMatchPeer::kJoin_Private:
			freeSlots = static_cast<int>(m_optionsState.m_options.m_playerMax) - GetPlayerNum(peer);
			break;
		default:
			freeSlots = -1;
			break;
		}
		if (wanted > freeSlots)
		{
			RaceNetDebugPrintf("net: no free slots to join session\n");
			peer->Kick(kKick_NoFreeSlots);
			return;
		}
		for (;;)
		{
			do
			{
				g_SumoNet_NextPeerBase += 8;
			} while (g_SumoNet_NextPeerBase == 0);
			const unsigned short id = g_SumoNet_NextPeerBase;
			unsigned int i = 0;
			for (; i < m_numPeers; ++i)
			{
				const SumoNet::NetMatchPeer* const other = m_pPeers[i];
				if (other != 0 && other->m_id.m_uData == id)
				{
					break;
				}
			}
			if (i >= m_numPeers)
			{
				peer->SetId(SumoNet::NetId(id));
				RaceNetDebugPrintf("net: client joined the session\n");
				return;
			}
		}
	}

	// a packet to the host from a peer it knows; false for one it does not expect
	bool NetMatch::host_got_packet(SumoNet::NetPacket::Type type, SumoNet::NetInPacket& part, SumoNet::NetMatchPeer* peer)
	{
		const int status = peer->m_status;
		if (status == SumoNet::NetMatchPeer::kStatus_Kicked || status == SumoNet::NetMatchPeer::kStatus_Gone)
		{
			return false;
		}
		RaceNetDebugPrintf("HOST PACKET (%d) FROM %016llx\n", type, peer->m_address.m_id.m_steamId);
		switch (type)
		{
		case SumoNet::NetPacket::Type_JoinRequest:
			RaceNetDebugPrintf("net: got join request\n");
			read_join_request(&part, peer);
			return true;
		case SumoNet::NetPacket::Type_JoinData:
			RaceNetDebugPrintf("net: got join data from %d\n", peer->m_id.m_uData >> 3);
			read_join_complete_data(&part, peer);
			return true;
		case SumoNet::NetPacket::Type_Leave:
			RaceNetDebugPrintf("net: got KICK_ME from %d-%s\n", peer->m_id.m_uData, &peer->m_players[0]);
			peer->SetStatus(SumoNet::NetMatchPeer::kStatus_Gone);
			return true;
		}
		RaceNetDebugPrintf("net: weird, host got unexpected message type %d\n", type);
		return false;
	}
}

// a request from an address with no peer yet: a new peer for it, joined up if the match has room
bool NetMatch_OnJoinRequest(SumoNet::NetMatch* match, SumoNet::NetInPacket* part, const SumoNet::NetAddr* sender)
{
	RaceNetDebugPrintf("net: got connection request\n");
	SumoNet::NetMatchPeer* const peer = SumoNet::g_NetManager.GetMatch()->AddPeer();
	if (peer == 0)
	{
		return false;
	}
	match->m_flowControl.RegisterPeer(peer);
	peer->m_address.m_valid = sender->m_valid;
	peer->m_address.m_id = sender->m_id;
	match->read_join_request(part, peer);
	qsort(match->m_pPeers, match->m_numPeers, sizeof(match->m_pPeers[0]), &NetMatch_ComparePeerIds);
	return true;
}

// A new match: its members made, nothing joined, and listening for Steam's lobby join requests.
namespace SumoNet
{
	NetMatch::NetMatch()
		: m_pSocket(0),
		m_lobbyJoinRequested(this, &SumoNet::NetMatch::OnGameLobbyJoinRequested)
	{
		m_hostMine = 0;
		for (int i = 0; i < 13; ++i)
		{
			m_pendingIds[i] = SumoNet::NetId();
			m_joinSyncIds[i] = SumoNet::NetId();
		}
		memset(m_pPeers, 0, sizeof(m_pPeers));
		memset(m_recentMatches, 0, sizeof(m_recentMatches));
		memset(m_bannedIds, 0, sizeof(m_bannedIds));
		m_lanInvited = 0;
		m_joinSynced = 0;
		m_state = StateType_Idle;
		m_errorCode = 0;
		m_numJoinSyncIds = 0;
		m_numPeers = 0;
		m_pMyPeer = 0;
		m_pHostPeer = 0;
		m_numBannedIds = 0;
		m_nextBannedId = 0;
		m_numRecentMatches = 0;
		m_nextRecentMatch = 0;
		m_pfnInitialised = 0;
		m_pInitialisedData = 0;
		m_lastGoodTime = 0;
		m_lastJoinRequest = 0;
	}

	// While joining: every peer the host listed must be known and connected before the lobby opens. One
	// that has been alive for 30 seconds without a connection makes this peer send the host its leave.
	void NetMatch::UpdatePeerToPeerCheck()
	{
		if (m_numJoinSyncIds == 0)
		{
			return;
		}
		bool ready = true;
		for (int i = 0; i < m_numJoinSyncIds; ++i)
		{
			bool known = false;
			for (unsigned int j = 0; j < m_numPeers; ++j)
			{
				SumoNet::NetMatchPeer* const peer = m_pPeers[j];
				if (peer == 0 || peer->m_id.m_uData != m_joinSyncIds[i].m_uData)
				{
					continue;
				}
				const int status = peer->m_status;
				if (status != SumoNet::NetMatchPeer::kStatus_None && status != SumoNet::NetMatchPeer::kStatus_Kicked && status != SumoNet::NetMatchPeer::kStatus_Gone)
				{
					known = true;
					if (peer->m_connectionState == 0)
					{
						ready = false;
					}
					if (static_cast<int>(SumoNet::GetNetTime()) - static_cast<int>(peer->m_startAliveTime) >= 30000)
					{
						RaceNetDebugPrintf("NetMatch: Peer to peer connectivity to %d failed\n", peer->m_id.m_uData);
						if (m_pHostPeer != 0)
						{
							m_pHostPeer->SendLeave();
						}
					}
				}
				break;
			}
			if (!known)
			{
				ready = false;
			}
		}
		if (!ready)
		{
			return;
		}
		m_joinSynced = 0;
		m_numJoinSyncIds = 0;
		Run();
	}

	// A client watches its host. In a running match a host that has stopped answering (4 s, 8 s when lenient) or is
	// leaving means looking for the next host, and after 20 s (28 s when lenient) the host is given up: a running match
	// marks it gone, and a match still joining has failed. While it answers, the client asks to join every 100 ms and,
	// once accepted, tells the host its players. Returns whether the host is in order.
	bool NetMatch::talk_to_host()
	{
		if (m_pHostPeer->m_status == SumoNet::NetMatchPeer::kStatus_Kicked)
		{
			return false;
		}
		if (m_state == StateType_Running)
		{
			const int silence = m_matchState.GetLenientTimeouts() ? 8000 : 4000;
			if (m_pHostPeer->m_status == SumoNet::NetMatchPeer::kStatus_Gone || m_pHostPeer->GetIdleTime() >= silence ||
				m_pHostPeer->m_flags.m_lobbyReturn)
			{
				FindNextMigrateHost();
			}
		}
		const int giveUp = m_matchState.GetLenientTimeouts() ? 28000 : 20000;
		SumoNet::NetMatchPeer* const host = m_pHostPeer;
		if (host->GetIdleTime() >= giveUp)
		{
			if (m_state != StateType_Running)
			{
				m_state = StateType_Failed;
				return false;
			}
			RaceNetDebugPrintf("NetMatch: host's connection timed out\n");
			m_pHostPeer->SetStatus(SumoNet::NetMatchPeer::kStatus_Kicked);
			return false;
		}
		if (host->m_status == SumoNet::NetMatchPeer::kStatus_Kicked || host->m_status == SumoNet::NetMatchPeer::kStatus_Gone)
		{
			return false;
		}
		SumoNet::NetMatchPeer* const me = m_pMyPeer;
		if (me->m_status == SumoNet::NetMatchPeer::kStatus_None)
		{
			if (SumoNet::GetNetTime() - m_lastJoinRequest > 100)
			{
				RaceNetDebugPrintf("NetMatch: sending join request (%d players, type %d)\n", me->m_numPlayers, me->m_private);
				SumoNet::NetSizedOutPacket<256> packet;
				me->WriteJoinFlags(&packet);
				host->send_packet(SumoNet::NetPacket::Type_JoinRequest, &packet);
				m_lastJoinRequest = SumoNet::GetNetTime();
			}
		}
		else if (me->m_status == SumoNet::NetMatchPeer::kStatus_Joining && !m_hostManager.IsSynced())
		{
			RaceNetDebugPrintf("NetMatch: sending join complete\n");
			SumoNet::NetSizedOutPacket<256> packet;
			me->WritePlayers(&packet);
			host->send_packet(SumoNet::NetPacket::Type_JoinData, &packet);
		}
		return true;
	}

	// The match ends here: while it runs, the host tells every other peer it leaves (type 6 with my
	// id) and a client tells the host; then every peer and every part of the match is reset, the
	// voice's match context emptied and the match left idle.
	void NetMatch::Reset()
	{
		if (IsRunning())
		{
			if (IsHost())
			{
				SumoNet::NetSizedOutPacket<256> packet;
				m_pMyPeer->m_id.Write(&packet);
				for (int i = 0; i < m_numPeers; ++i)
				{
					SumoNet::NetMatchPeer* const peer = m_pPeers[i];
					if (peer == 0 || peer == m_pMyPeer)
					{
						continue;
					}
					if (peer->m_status != SumoNet::NetMatchPeer::kStatus_None)
					{
						peer->send_packet(SumoNet::NetPacket::Type_HostLeaving, &packet);
					}
					peer->Flush();
				}
			}
			else if (m_pHostPeer != 0)
			{
				m_pHostPeer->SendLeave();
			}
		}
		for (int i = 0; i < m_numPeers; ++i)
		{
			m_pPeers[i]->Reset();
		}
		m_rosterGenerator.Reset();
		m_packetQueue.Clear();
		SumoNet::g_NetManager.m_pRankings->Reset();
		m_presence.Close();
		m_notifications.Clear();
		m_flowControl.Reset();
		m_packetManager.Reset();
		m_hostManager.Reset();
		m_peerListState.Reset();
		m_matchState.Reset();
		m_setupState.Reset();
		m_optionsState.Reset();
		SumoNet::g_NetManager.m_pVoice->ClearMatchLocals();
		m_lanInvited = 0;
		m_joinSynced = 0;
		m_state = StateType_Idle;
		m_errorCode = 0;
		m_pMyPeer = 0;
		m_pHostPeer = 0;
		m_lastGoodTime = 0;
		m_lastJoinRequest = 0;
		m_numJoinSyncIds = 0;
		m_numPeers = 0;
		m_numBannedIds = 0;
		m_nextBannedId = 0;
	}

	void NetMatch::HeartBeatCB(int, SumoNet::NetInPacket&, void*, void*)
	{
	}
}
