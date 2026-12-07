#include "SlMemory/Common/SlMemory.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include "NetPlay.h"
#include "SumoNetSizedOutPacket.h"
#include "SumoNetTime.h"
#include <windows.h>
#include "NetId.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/NetUtilAppImpl.h"

namespace SumoNet
{
	void NetPlay::StartTurn(int turn)
	{
		m_requestedTurn.m_turn = turn;
		m_flags.m_syncTimeSet = 0;
		m_flags.m_startRequested = 1;
	}

	void NetPlay::MoveToPreTurnState()
	{
		m_turnWord.m_ready = 0;
		m_state = StateType_PreTurn;
	}

	void NetPlay::MoveToMidTurnState()
	{
		m_flags.m_startRequested = 0;
		m_state = StateType_MidTurn;
		if (!m_flags.m_syncTimeSet)
		{
			RaceNetDebugPrintf("MoveToMidTurnState warning: sync time not set\n");
			m_flags.m_syncTimeSet = 1;
			m_sequenceBase = 0;
		}
	}

	void NetPlay::MoveToPostTurnState()
	{
		m_state = StateType_PostTurn;
	}

	int NetPlay::GetPreTurnPeerNum() const
	{
		return m_numPreTurnPeers;
	}

	void* NetPlay::GetPreTurnPeer(int peer) const
	{
		return const_cast<Peer*>(&m_preTurnPeers[peer]);
	}
}   // namespace SumoNet
namespace
{
	const unsigned int kPeerFlag_Started = 1;

	enum
	{
		kMessage_Join = 0,
		kMessage_PreTurn = 1,
		kMessage_MidTurn = 2,
		kMessage_PostTurn = 3
	};

	typedef SumoNet::NetPlay::Peer PreTurnPeer;
}

namespace SumoNet
{
	NetPlay::NetPlay(int reliableChannel, int unreliableChannel)
	{
		m_channelA = static_cast<unsigned char>(reliableChannel);
		m_channelB = static_cast<unsigned char>(unreliableChannel);
		m_pMatch = 0;
		m_numPreTurnPeers = 0;
	}

	NetPlay::~NetPlay()
	{
		Release();
	}

	// both channels' callbacks dropped while the match runs
	void NetPlay::Release()
	{
		if (m_pMatch != 0 && m_pMatch->IsRunning())
		{
			m_pMatch->UnregisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channelA);
			m_pMatch->UnregisterCallback(SumoNet::NetPacketManager::DeliveryType_Unreliable, m_channelB);
		}
	}

	void NetPlay::Reset()
	{
		Release();
		m_pMatch = 0;
		m_numPreTurnPeers = 0;
	}

// PreUpdate: with a session the frame time is measured: the milliseconds since the net
// manager's start (a FILETIME) give the step from the last frame's, added to the play time while playing (flag 8).
	void NetPlay::PreUpdate()
	{
		if (m_pMatch == 0)
		{
			return;
		}
		const int time = static_cast<int>(SumoNet::GetNetTime());
		const int step = time - m_time;
		m_timeStep = step;
		m_time = time;
		if (m_flags.m_syncTimeSet)
		{
			m_sequenceBase += step;
		}
	}

	bool NetPlay::IsTurnRunning() const
	{
		if (m_pMatch == 0)
		{
			return 0;
		}
		const StateType state = m_state;
		if (state == StateType_PreTurnStarted || state == StateType_PreTurnCountDown)
		{
			return m_turnWord.m_countDown == 0 ? 1 : 0;
		}
		return state == StateType_MidTurn ? 1 : 0;
	}

	// INDEX of the pre-turn peer with the id (the count when there is none)
	bool NetPlay::FindPreTurnPeer(const SumoNet::NetId& id, int& index) const
	{
		for (index = 0; index < m_numPreTurnPeers; ++index)
		{
			if (m_preTurnPeers[index].m_id == id)
			{
				return true;
			}
		}
		return false;
	}

	// the host's mid-turn message: its record looked for (nothing uses it), then the turn's middle
	void NetPlay::RecvReliableMidTurnMessage(SumoNet::NetInPacket&)
	{
		int index;
		FindPreTurnPeer(m_pMatch->GetHostPeer()->GetId(), index);
		MoveToMidTurnState();
	}

	// the reliable channel's messages (a static callback; the play is its data)
	void NetPlay::RecvMessageCallback(int, SumoNet::NetInPacket& packet, void*, void* data)
	{
		NetPlay* const play = static_cast<NetPlay*>(data);
		const unsigned int type = packet.Read(2);
		const unsigned int parity = packet.Read(1);
		if (play == 0 || parity != (play->m_pMatch->GetRoundNum() & 1) || type == kMessage_Join)
		{
			return;
		}
		if (type == kMessage_PreTurn)
		{
			play->RecvReliablePreTurnMessage(packet);
		}
		else if (type == kMessage_MidTurn)
		{
			play->RecvReliableMidTurnMessage(packet);
		}
		else if (type == kMessage_PostTurn)
		{
			play->RecvReliablePostTurnMessage(packet);
		}
	}

	// the unreliable channel's packets (a static callback; the peer and the play are its data)
	void NetPlay::RecvUnreliableCallback(int, SumoNet::NetInPacket& packet, void* peer, void* data)
	{
		static_cast<NetPlay*>(data)->RecvPacket(packet, peer);
	}

	// the match taken on: the time started, both channels made (unless they are), the message
	// callbacks registered, and the peers joined
	void NetPlay::Init(SumoNet::NetMatch* match)
	{
		m_flags.m_startRequested = 0;
		m_pMatch = match;
		m_time = static_cast<int>(SumoNet::GetNetTime());
		if (!match->IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channelA, true, false))
		{
			match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channelA, true, false);
			match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Unreliable, m_channelB, true, false);
		}
		match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channelA, RecvMessageCallback, this);
		match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Unreliable, m_channelB, RecvUnreliableCallback, this);
		Join();
	}

	// While the match is playing (state 3): before a turn, a requested start (flag 4) begins the count
	// down; then the state's update and its packets.
	void NetPlay::Update()
	{
		const SumoNet::NetMatch* const match = m_pMatch;
		if (match == 0 || !match->IsRunning())
		{
			return;
		}
		switch (m_state)
		{
		case StateType_Joined:
			break;
		case StateType_PreTurn:
			if (m_flags.m_startRequested)
			{
				m_state = StateType_PreTurnStarted;
				m_turnWord.m_countDown = m_requestedTurn.m_turn;
			}
			// fall through
		case StateType_PreTurnStarted:
		case StateType_PreTurnCountDown:
			UpdatePreTurn();
			break;
		case StateType_MidTurn:
			UpdateTurn();
			break;
		case StateType_PostTurn:
			UpdatePostTurn();
			break;
		}
		switch (m_state)
		{
		case StateType_PreTurnStarted:
		case StateType_PreTurnCountDown:
			SendPreTurnStartedUpdatePacket();
			break;
		case StateType_MidTurn:
			SendTurnUpdatePacket();
			break;
		case StateType_PostTurn:
			UpdatePostTurn();
			break;
		}
	}

	// An unreliable packet from a peer: when it is one of the turn's peers and of this parity (and the
	// turn is not over), the peer has started; a count down in it is taken on, and any rest of the
	// packet is the turn data.
	void NetPlay::RecvPacket(SumoNet::NetInPacket& packet, void* data)
	{
		const SumoNet::NetMatchPeer* const peer = static_cast<const SumoNet::NetMatchPeer*>(data);
		if (peer == 0 || m_pMatch == 0)
		{
			return;
		}
		const unsigned int parity = packet.Read(1);
		int index;
		if (!FindPreTurnPeer(peer->GetId(), index) || parity != (m_flags.m_parity & 1u) || m_state == StateType_PostTurn)
		{
			return;
		}
		PreTurnPeer& record = m_preTurnPeers[index];
		const int countingDown = packet.Read(1);
		record.m_flags |= kPeerFlag_Started;
		if (countingDown != 0)
		{
			UpdatePreTurnCountDown(packet.Read(0xE), record);
		}
		if (packet.m_bitPos != packet.m_numBits)
		{
			ReadTurnPacket(packet, index);
		}
	}

	// The host lists the round's playing peers (all but itself), with a new seed, and sends each the
	// list; a client asks the host to be let in (state 1).
	void NetPlay::Join()
	{
		SumoNet::NetMatch* const match = m_pMatch;
		if (m_pMatch->IsHost())
		{
			const SumoNet::NetMatchPeer* const myPeer = match->m_pMyPeer;
			m_flags.m_parity = 0;
			m_seed = Net_GetRandInt();
			m_numPreTurnPeers = 0;
			for (int i = 0; i < m_pMatch->m_numPeers; ++i)
			{
				const SumoNet::NetMatchPeer* const peer = m_pMatch->GetPeerInRound(i);
				if (peer != 0
					&& m_pMatch->m_setupState.IsPeerPlayerPresent(peer) && peer != myPeer)
				{
					PreTurnPeer& record = m_preTurnPeers[m_numPreTurnPeers];
					record.m_flags &= ~kPeerFlag_Started;
					record.m_id = peer->m_id.m_uData;
					++m_numPreTurnPeers;
				}
			}
			for (int i = 0; i < m_numPreTurnPeers; ++i)
			{
				SendReliablePreTurnMessage(m_preTurnPeers[i]);
			}
			MoveToPreTurnState();
			return;
		}
		SumoNet::NetSizedOutPacket<256> packet;
		packet.Write(kMessage_Join, 2);
		packet.Write(m_pMatch->GetRoundNum() & 1, 1);
		const SumoNet::NetMatchPeer* const host = match->m_pHostPeer;
		if (host != 0)
		{
			match->ReliableSend(host->m_id, packet, m_channelA, SumoNet::NetReliable::PriorityType_Default, 0, 0);
		}
		m_state = StateType_Joined;
	}

	// Counting down to the turn once every peer has started: the count drops by the frame step; at
	// zero the turn's time starts and the host tells the peers the turn starts and starts it.
	void NetPlay::UpdatePreTurn()
	{
		if (!m_flags.m_startRequested || m_turnWord.m_countDown == 0 || !HavePeersStarted())
		{
			return;
		}
		const unsigned int step = m_timeStep;
		if (m_turnWord.m_countDown < step)
		{
			m_turnWord.m_countDown = 0;
		}
		else
		{
			m_turnWord.m_countDown = m_turnWord.m_countDown - step;
		}
		const unsigned int countDown = m_turnWord.m_countDown;
		m_state = StateType_PreTurnCountDown;
		if (countDown == 0)
		{
			m_flags.m_syncTimeSet = 1;
			m_sequenceBase = 0;
		}
		if (m_pMatch->IsHost() && countDown == 0)
		{
			SumoNet::NetSizedOutPacket<256> packet;
			packet.Write(kMessage_MidTurn, 2);
			packet.Write(m_pMatch->GetRoundNum() & 1, 1);
			for (int i = 0; i < m_numPreTurnPeers; ++i)
			{
				SumoNet::NetMatchPeer* const peer = m_pMatch->GetPeerInRound(SumoNet::NetId(m_preTurnPeers[i].m_id));
				if (peer != 0)
				{
					m_pMatch->ReliableSend(peer->GetId(), packet, m_channelA, SumoNet::NetReliable::PriorityType_Default, 0, 0);
				}
			}
			MoveToMidTurnState();
		}
	}

	// In the turn: when the host's turn has its outcome, the peers are sent it
	// and the turn ends.
	void NetPlay::UpdateTurn()
	{
		if (!m_pMatch->IsHost())
		{
			int index;
			FindPreTurnPeer(m_pMatch->GetHostPeer()->GetId(), index);
			return;
		}
		if (IsTurnOutCome() == 0)
		{
			return;
		}
		SumoNet::NetSizedOutPacket<256> packet;
		packet.Write(kMessage_PostTurn, 2);
		packet.Write(m_pMatch->GetRoundNum() & 1, 1);
		WriteTurnOutComePacket(packet);
		for (int i = 0; i < m_numPreTurnPeers; ++i)
		{
			SumoNet::NetMatchPeer* const peer = m_pMatch->GetPeerInRound(SumoNet::NetId(m_preTurnPeers[i].m_id));
			if (peer != 0)
			{
				m_pMatch->ReliableSend(peer->GetId(), packet, m_channelA, SumoNet::NetReliable::PriorityType_Default, 0, 0);
			}
		}
		MoveToPostTurnState();
		UpdatePostTurn();
	}

	// After a turn the host bumps the parity, takes a new seed, drops the peers that left the round
	// (the rest have not started the next turn yet), sends each its list and starts the next.
	void NetPlay::UpdatePostTurn()
	{
		if (!m_pMatch->IsHost())
		{
			return;
		}
		++m_flags.m_parity;
		m_seed = Net_GetRandInt();
		for (int i = static_cast<int>(m_numPreTurnPeers) - 1; i >= 0; --i)
		{
			PreTurnPeer& record = m_preTurnPeers[i];
			if (m_pMatch->GetPeerInRound(SumoNet::NetId(record.m_id)) != 0)
			{
				record.m_flags &= ~kPeerFlag_Started;
				continue;
			}
			memmove(&record, &record + 1, (m_numPreTurnPeers - i - 1) * sizeof(PreTurnPeer));
			--m_numPreTurnPeers;
		}
		for (unsigned int i = 0; i < m_numPreTurnPeers; ++i)
		{
			SendReliablePreTurnMessage(m_preTurnPeers[i]);
		}
		MoveToPreTurnState();
	}

	// every peer of the turn still in the round has started (the play in EAX)
	bool NetPlay::HavePeersStarted()
	{
		const int count = m_numPreTurnPeers;
		for (int i = 0; i < count; ++i)
		{
			const PreTurnPeer& record = m_preTurnPeers[i];
			if (m_pMatch->GetPeerInRound(SumoNet::NetId(record.m_id)) != 0 && (record.m_flags & kPeerFlag_Started) == 0)
			{
				RaceNetDebugPrintf("Waiting Peers\n");
				return false;
			}
		}
		return true;
	}

	// The host's list for one peer: the start flag, the count, the seed and the peers' ids (the
	// receiver's own id given as the host's), sent reliably.
	void NetPlay::SendReliablePreTurnMessage(Peer& target)
	{
		SumoNet::NetMatch* const match = m_pMatch;
		const unsigned short targetBase = target.m_id & 0xFFF8;
		const SumoNet::NetMatchPeer* targetPeer = 0;
		for (unsigned int i = 0; i < match->m_numPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = match->m_pPeers[i];
			if (peer != 0 && peer->m_id.m_uData == targetBase)
			{
				targetPeer = peer;
				break;
			}
		}
		unsigned short ids[12] = { 0 };
		for (unsigned int i = 0; i < m_numPreTurnPeers; ++i)
		{
			unsigned short id = m_preTurnPeers[i].m_id;
			if (targetPeer->m_id.m_uData == id)
			{
				id = match->m_pMyPeer->m_id.m_uData;
			}
			ids[i] = id;
		}
		SumoNet::NetSizedOutPacket<256> packet;
		packet.Write(kMessage_PreTurn, 2);
		packet.Write(m_pMatch->GetRoundNum() & 1, 1);
		packet.Write(m_flags.m_parity & 1u, 1);
		packet.Write(m_numPreTurnPeers, 4);
		packet.Write(m_seed, 16);
		packet.WriteBytes(reinterpret_cast<const unsigned char*>(ids), m_numPreTurnPeers * 2);
		if (targetPeer != 0)
		{
			match->ReliableSend(targetPeer->m_id, packet, m_channelA, SumoNet::NetReliable::PriorityType_Default, 0, 0);
		}
	}

	// A client's list from the host: taken on while waiting to join or after a turn (state 1 or 6:
	// the parity, the seed and the peers, none started), and the next turn's wait begins (the packet
	// in EAX).
	void NetPlay::RecvReliablePreTurnMessage(SumoNet::NetInPacket& packet)
	{
		const unsigned int parity = packet.Read(1);
		const unsigned int count = packet.Read(4);
		const StateType state = m_state;
		if (state == StateType_Joined || state == StateType_PostTurn)
		{
			const unsigned int seed = packet.Read(16);
			m_flags.m_parity = parity;
			m_seed = static_cast<unsigned short>(seed);
			m_numPreTurnPeers = static_cast<unsigned char>(count);
			for (unsigned int i = 0; i < count; ++i)
			{
				m_preTurnPeers[i].m_idBytes[0] = static_cast<unsigned char>(packet.Read(8));
				m_preTurnPeers[i].m_idBytes[1] = static_cast<unsigned char>(packet.Read(8));
				m_preTurnPeers[i].m_flags &= ~kPeerFlag_Started;
			}
			MoveToPreTurnState();
		}
		int hostIndex;
		FindPreTurnPeer(m_pMatch->GetHostPeer()->GetId(), hostIndex);
	}

	// the turn's outcome from the host and the turn's end.
	void NetPlay::RecvReliablePostTurnMessage(SumoNet::NetInPacket& packet)
	{
		int hostIndex;
		FindPreTurnPeer(m_pMatch->GetHostPeer()->GetId(), hostIndex);
		ReadTurnOutComePacket(packet);
		MoveToPostTurnState();
	}

	// the start flag and, while counting down, the count down, to every peer unreliably
	void NetPlay::SendPreTurnStartedUpdatePacket()
	{
		SumoNet::NetSizedOutPacket<256> packet;
		packet.Write(m_flags.m_parity & 1u, 1);
		if (m_state == StateType_PreTurnCountDown)
		{
			packet.Write(1, 1);
			packet.Write(m_turnWord.m_countDown, 14);
		}
		else
		{
			packet.Write(0, 1);
		}
		SendUnreliablePacket(packet);
	}

	// the start flag and the turn's data, sent when there is any
	void NetPlay::SendTurnUpdatePacket()
	{
		SumoNet::NetSizedOutPacket<512> packet;
		packet.Write(m_flags.m_parity & 1u, 1);
		packet.Write(0, 1);
		const int header = packet.m_bitPos;
		WriteTurnPacket(packet);
		if (header != packet.m_bitPos)
		{
			SendUnreliablePacket(packet);
		}
	}

	// a packet to every peer of the turn still in the round, on the unreliable channel
	void NetPlay::SendUnreliablePacket(const SumoNet::NetOutPacket& packet)
	{
		for (int i = 0; i < m_numPreTurnPeers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = m_pMatch->GetPeerInRound(SumoNet::NetId(m_preTurnPeers[i].m_id));
			if (peer != 0)
			{
				m_pMatch->UnreliableSend(peer->m_id, packet, m_channelB, SumoNet::NetUnreliable::PriorityType_Medium, 10);
			}
		}
	}

	// A peer's count down: while counting, a peer behind ours (allowing for the frame step) pulls
	// ours back (never to zero: 1 at least).
	void NetPlay::UpdatePreTurnCountDown(int countDown, Peer& peer)
	{
		const StateType state = m_state;
		if (state != StateType_PreTurn && state != StateType_PreTurnStarted && state != StateType_PreTurnCountDown)
		{
			return;
		}
		const SumoNet::NetMatchPeer* const roundPeer = m_pMatch->GetPeerInRound(SumoNet::NetId(peer.m_id));
		if (roundPeer == 0)
		{
			return;
		}
		int behind = countDown - roundPeer->m_latency;
		if (behind < 0)
		{
			behind = 0;
		}
		if (m_turnWord.m_countDown > static_cast<unsigned int>(behind + m_timeStep * 2))
		{
			RaceNetDebugPrintf("NetPlay::UpdatePreTurnCountDown - received a smaller count down\n");
			m_turnWord.m_countDown = m_timeStep + behind;
			if (m_turnWord.m_countDown == 0)
			{
				m_turnWord.m_countDown = 1;
			}
		}
	}
}   // namespace SumoNet
