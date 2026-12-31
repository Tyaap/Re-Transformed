// A peer of the match: its latency, status (4 and 5 are leaving / gone), player count, four
// players and its flags byte (bit 1 ready in the lobby, bit 2 asked to return to the lobby, bit 3
// game ended).
#include "SumoNetMatchPeer.h"
#include "SlMemory/Common/SlMemory.h"
#include "NetManager.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include "NetOutPacket.h"
#include "SumoNetSizedOutPacket.h"
#include "SumoNetTime.h"
#include "SumoNetVoiceManager.h"
#include "NetInPacket.h"
#include "SumoNetCoalescePacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SumoNetMatch.h"
#include <windows.h>

namespace SumoNet
{
	// the voice flag channel's callback (registered with the packet manager): the peer reads its voice flags from the packet
	void NetMatchPeer::RecvVoiceFlagsCallback(int, SumoNet::NetInPacket& packet, void* peer, void*)
	{
		static_cast<SumoNet::NetMatchPeer*>(peer)->m_voice.ReadVoiceFlags(packet);
	}

	const SumoNet::NetId& NetMatchPeer::GetId() const
	{
		return m_id;
	}

	void NetMatchPeer::ClearHeartBeatTime()
	{
		m_heartBeatTime = SumoNet::GetNetTime();
	}

	void NetMatchPeer::ClearIdleTime()
	{
		m_lastHeard = SumoNet::GetNetTime();
	}

	// how long since the peer was last heard from, in ms
	int NetMatchPeer::GetIdleTime() const
	{
		return static_cast<int>(SumoNet::GetNetTime()) - static_cast<int>(m_lastHeard);
	}

	int NetMatchPeer::GetLatency() const
	{
		return m_latency;
	}
}

// the peer leaving or left (status 4 or 5)
bool NetMatch_IsLeaving(const SumoNet::NetMatchPeer* peer)
{
	const int state = peer->m_status;
	return state == SumoNet::NetMatchPeer::kStatus_Kicked || state == SumoNet::NetMatchPeer::kStatus_Gone;
}

namespace SumoNet
{
	// the peer's id, and its four players' ids (the peer's id with the player number in the low bits)
	void NetMatchPeer::SetId(SumoNet::NetId id)
	{
		m_id = id;
		for (int i = 0; i < 4; ++i)
		{
			m_players[i].m_id.m_uData = static_cast<unsigned short>(i | id.m_uData);
		}
	}

	int NetMatchPeer::GetStatus() const
	{
		return m_status;
	}

	int NetMatchPeer::GetNumPlayers() const
	{
		return m_numPlayers;
	}

	NetMatchPlayer* NetMatchPeer::GetPlayer(int index)
	{
		return &m_players[index];
	}

	bool NetMatchPeer::IsLobbyReturnRequested() const
	{
		return m_flags.m_lobbyReturn;
	}

	bool NetMatchPeer::IsGameEnded() const
	{
		return m_flags.m_gameEnded;
	}

	bool NetMatchPeer::IsLobbyReady() const
	{
		return m_flags.m_lobbyReady;
	}

	// The setters store the new values (a player's rank stats, its three sticker bytes, the flag bits) and tell the
	// peer's change notifier which property changed (rank stats, stickers, lobby return, game ended, lobby ready) only when
	// a value really changed.
	void NetMatchPeer::SetPlayerRankStats(int player, unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e)
	{
		NetMatchPlayer& stats = m_players[player];
		const bool changed = !(stats.m_rankStats[0] == a && stats.m_rankStats[1] == b && stats.m_rankStats[2] == c && stats.m_rankStats[3] == d && stats.m_rankStats[4] == e);
		stats.m_rankStats[0] = a;
		stats.m_rankStats[1] = b;
		stats.m_rankStats[2] = c;
		stats.m_rankStats[3] = d;
		stats.m_rankStats[4] = e;
		if (changed)
		{
			PeerDataChanged(kProperty_RankStats);
		}
	}

	void NetMatchPeer::SetPlayerStickers(int player, int first, int second, int third)
	{
		NetMatchPlayer& stickers = m_players[player];
		const bool changed = !(stickers.m_stickers[0] == first && stickers.m_stickers[1] == second && stickers.m_stickers[2] == third);
		stickers.m_stickers[0] = static_cast<unsigned char>(first);
		stickers.m_stickers[1] = static_cast<unsigned char>(second);
		stickers.m_stickers[2] = static_cast<unsigned char>(third);
		if (changed)
		{
			PeerDataChanged(kProperty_Stickers);
		}
	}

	void NetMatchPeer::SetLobbyReturnRequest(bool request)
	{
		const bool changed = m_flags.m_lobbyReturn != request;
		m_flags.m_lobbyReturn = request;
		if (changed)
		{
			PeerDataChanged(kProperty_LobbyReturn);
		}
	}

	void NetMatchPeer::SetGameEnded(bool ended)
	{
		const bool changed = m_flags.m_gameEnded != ended;
		m_flags.m_gameEnded = ended;
		if (changed)
		{
			PeerDataChanged(kProperty_GameEnded);
		}
	}

	void NetMatchPeer::SetLobbyReady(bool ready)
	{
		const bool changed = m_flags.m_lobbyReady != ready;
		m_flags.m_lobbyReady = ready;
		if (changed)
		{
			PeerDataChanged(kProperty_LobbyReady);
		}
	}

	// Outside a running round a player's flags go with the character; a player who had one (bit 0)
	// tells the others.
	void NetMatchPeer::ResetPlayerCharacter(int player)
	{
		unsigned char& flags = m_players[player].m_character.m_data;
		const bool hadCharacter = (flags & NetCharacter::kCharacter_Initialised) != 0;
		const SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (!match->HasRoundStarted())
		{
			flags = 0;
		}
		if (hadCharacter)
		{
			PeerDataChanged(kProperty_Character);
		}
	}

	// A player's character: outside a running round it is taken at once; a different one (the byte
	// differs, or the player had none) tells the others.
	void NetMatchPeer::SetPlayerCharacter(int player, const SumoNet::NetCharacter& character)
	{
		unsigned char& flags = m_players[player].m_character.m_data;
		bool changed = true;
		if ((flags & NetCharacter::kCharacter_Initialised) != 0 && ((flags ^ character.m_data) & NetCharacter::kCharacter_Initialised) == 0)
		{
			const bool sameCharacter = ((flags ^ character.m_data) & NetCharacter::kCharacter_IdMask) == 0;
			if (sameCharacter)
			{
				changed = false;
			}
		}
		const SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (!match->HasRoundStarted())
		{
			flags = character.m_data;
		}
		if (changed)
		{
			PeerDataChanged(kProperty_Character);
		}
	}

	// a vote is stored one up (0: none); it does not change while a round is running
	void NetMatchPeer::SetPlayerVote(int player, int vote)
	{
		int& current = m_players[player].m_iVote;
		const bool changed = !(current > 0 && vote == current - 1);
		const SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (!match->HasRoundStarted())
		{
			current = vote + 1;
		}
		if (changed)
		{
			PeerDataChanged(kProperty_Vote);
		}
	}

	void NetMatchPeer::ResetPlayerVote(int player)
	{
		int& vote = m_players[player].m_iVote;
		const bool cast = vote > 0;
		vote = 0;
		if (cast)
		{
			PeerDataChanged(kProperty_Vote);
		}
	}

	void NetMatchPeer::SetUnlockedCharacters(unsigned int characters)
	{
		const bool changed = m_unlockedCharacters != characters;
		m_unlockedCharacters = characters;
		if (changed)
		{
			PeerDataChanged(kProperty_UnlockedCharacters);
		}
	}

	int NetMatchPeer::IncrementPlayerScore(int player, int amount)
	{
		int& score = m_players[player].m_iScore;
		score += amount;
		if (amount != 0)
		{
			PeerDataChanged(kProperty_Score);
		}
		return score;
	}

	namespace
	{
		inline bool Writes(int type, int property)
		{
			return type == property || type == SumoNet::NetMatchPeer::kProperty_All;
		}

		// how many players a machine has; not in the original: no more than it has room for
		int ReadPlayerCount(SumoNet::NetInPacket* packet)
		{
			const int most = sizeof(SumoNet::NetMatchPeer::m_players) / sizeof(SumoNet::NetMatchPlayer);
			const int count = packet->Read(3);
			return count < most ? count : most;
		}
	}

	// a join request: how many players and whether as private slots
	void NetMatchPeer::WriteJoinFlags(SumoNet::NetOutPacket* packet) const
	{
		packet->Write(m_numPlayers, 3);
		packet->Write(m_private, 1);
	}

	void NetMatchPeer::ReadJoinFlags(SumoNet::NetInPacket* packet)
	{
		m_numPlayers = ReadPlayerCount(packet);
		m_private = packet->Read(1);
	}

	// each player's name (31 characters, the terminator is not sent) and online id, a byte at a time
	void NetMatchPeer::WritePlayers(SumoNet::NetOutPacket* packet)
	{
		for (int i = 0; i < m_numPlayers; ++i)
		{
			const SumoNet::NetMatchPlayer& player = m_players[i];
			packet->WriteBytes(reinterpret_cast<const unsigned char*>(player.m_name), 31);
			packet->WriteBytes(player.m_onlineId.m_bytes, 16);
		}
	}

	// the type, then the property it names (or all of them for 14): private flag, player count,
	// players, status, the four flag bits, each player's ready flag and character, vote, score,
	// stickers and rank statistics, and the unlocked characters
	void NetMatchPeer::WritePeerData(int type, SumoNet::NetOutPacket* packet)
	{
		if (packet == 0)
		{
			return;
		}
		packet->Write(type, 4);
		if (Writes(type, kProperty_Private))
		{
			packet->Write(m_private, 2);
		}
		if (Writes(type, kProperty_NumPlayers))
		{
			packet->Write(m_numPlayers, 3);
		}
		if (Writes(type, kProperty_Players))
		{
			WritePlayers(packet);
		}
		if (Writes(type, kProperty_Status))
		{
			packet->Write(m_status, 4);
		}
		if (Writes(type, kProperty_Active))
		{
			packet->WriteBool(m_flags.m_active != 0);
		}
		if (Writes(type, kProperty_LobbyReturn))
		{
			packet->WriteBool(m_flags.m_lobbyReturn != 0);
		}
		if (Writes(type, kProperty_GameEnded))
		{
			packet->WriteBool(m_flags.m_gameEnded != 0);
		}
		if (Writes(type, kProperty_LobbyReady))
		{
			packet->WriteBool(m_flags.m_lobbyReady != 0);
		}
		if (Writes(type, kProperty_Character))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].write_character(packet);
			}
		}
		if (Writes(type, kProperty_Vote))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].write_vote(packet);
			}
		}
		if (Writes(type, kProperty_Score))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].write_score(packet);
			}
		}
		if (Writes(type, kProperty_Stickers))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].write_stickers(packet);
			}
		}
		if (Writes(type, kProperty_RankStats))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].write_rankstats(packet);
			}
		}
		if (Writes(type, kProperty_UnlockedCharacters))
		{
			packet->Write(m_unlockedCharacters, 32);
		}
	}

	// the changed property, written into a 256-byte packet, goes to the change callback (when one is
	// set with its data)
	void NetMatchPeer::PeerDataChanged(int property)
	{
		SumoNet::NetSizedOutPacket<256> packet;
		if (m_pfnDataChanged != 0 && m_pDataChangedData != 0)
		{
			WritePeerData(property, &packet);
			m_pfnDataChanged(packet, m_pDataChangedData);
		}
	}
}

// The peer's players added to the voice chat, and the channel of their voice flags open.
void NetMatchPeer_UpdateVoice(SumoNet::NetMatchPeer* peer)
{
	const SumoNet::NetOnlineId* ids[4];
	for (int i = 0; i < peer->m_numPlayers; ++i)
	{
		ids[i] = &peer->m_players[i].m_onlineId;
	}
	SumoNet::g_NetManager.m_pVoice->AddPeer(ids, peer->m_numPlayers, &peer->m_voice);
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (!match->IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType_Reliable, 3, false, false))
	{
		match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, 3, true, false);
		match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, 3, &SumoNet::NetMatchPeer::RecvVoiceFlagsCallback, peer);
	}
}

// What was gathered goes out as one datagram, its packet bytes and 28 bytes of IP and UDP headers
// taken from the send credit.
namespace SumoNet
{
	void NetMatchPeer::flush_packet()
	{
		if (m_outPacket.m_payload.m_bitPos == 0)
		{
			return;
		}
		RaceNetDebugPrintf("Flush Packets...\n");
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		match->m_pSocket->Send(m_address, m_outPacket.m_buffer, m_outPacket.m_payload.GetByteSize() + SumoNet::NetOutCoalescePacket::HEADER_BYTES);
		const int packetBytes = (m_outPacket.GetPayloadBitSize() + 7) / 8 - m_outPacket.GetVoiceByteSize();
		match->m_flowControl.m_credit -= static_cast<float>(packetBytes * 8 + 224);
		m_outPacket.Reset();
	}

	// The names and online ids of the peer's players; each id joins the match's recent players.
	void NetMatchPeer::ReadPlayers(SumoNet::NetInPacket& packet)
	{
		RaceNetDebugPrintf("NetMatchPeer: setting up peer: %d\n", m_id.m_uData >> 3);
		for (int i = 0; i < m_numPlayers; ++i)
		{
			packet.ReadBytes(reinterpret_cast<unsigned char*>(m_players[i].m_name), 31);
			m_players[i].m_name[31] = 0;
			packet.ReadBytes(m_players[i].m_onlineId.m_bytes, 16);
			SumoNet::g_NetManager.GetMatch()->AddRecentPlayer(m_players[i].m_onlineId);
		}
	}

	// The peer's pending voice joins the outgoing packet.
	void NetMatchPeer::send_voice()
	{
		SumoNet::NetSizedOutPacket<2048> packet;
		if (m_voice.m_numUsers != 0)
		{
			m_voice.WriteVoice(packet);
			if (packet.GetByteSize() != 0 && !m_outPacket.AddVoicePacket(packet))
			{
				RaceNetDebugPrintf("NetMatchPeer::flush_packet - No room for voice, discarding!\n");
			}
		}
	}

	// A connected peer plays (kStatus_Playing) while a round runs, it is in the setup and it has not left the
	// race; otherwise it waits (kStatus_Waiting). A playing peer is flagged active.
	void NetMatchPeer::set_my_data()
	{
		if (m_status >= kStatus_Waiting && !IsDying())
		{
			const SumoNet::NetMatchSetupState* const setup = SumoNet::g_NetManager.GetMatch()->GetSetupState();
			int slot;
			int player;
			if (SumoNet::g_NetManager.GetMatch()->HasRoundStarted() && setup->IsPlayer(m_id, slot, player) && !m_flags.m_lobbyReturn)
			{
				SetStatus(kStatus_Playing);
			}
			else
			{
				SetStatus(kStatus_Waiting);
			}
		}
		SetIsPlaying(IsLocalPlaying());
	}

	// The peer is sent a kick with the reason in 3 bits, once, and is forgotten (kStatus_Kicked).
	void NetMatchPeer::KickYou(int reason)
	{
		if (m_status == kStatus_Kicked || m_status == kStatus_Gone)
		{
			return;
		}
		SumoNet::NetSizedOutPacket<4> packet;
		packet.Write(reason, 3);
		send_packet(SumoNet::NetPacket::Type_Kick, &packet);
		flush_packet();
		const bool changed = m_status != kStatus_Kicked;
		m_status = kStatus_Kicked;
		if (changed)
		{
			PeerDataChanged(kProperty_Status);
		}
		RaceNetDebugPrintf("NetMatchPeer: Kicking %d-%s\n", m_id.m_uData >> 3, m_players[0].m_name);
	}

	// A peer's slot cleared for reuse.
	void NetMatchPeer::reset()
	{
		m_heartBeatTime = 0;
		m_lastHeard = 0;
		m_startAliveTime = 0;
		m_latency = 0;
		m_connectionState = 0;
		m_goodPings = 0;
		memset(m_pingTimes, 0, sizeof(m_pingTimes));
		memset(m_pingIds, 0, sizeof(m_pingIds));
		m_id.m_uData = 0;
		m_pingIndex = 0;
		m_outPacket.Reset();
		SumoNet::g_NetManager.m_pVoice->RemovePeer(&m_voice);
		m_private = kJoin_Public;
		m_status = kStatus_None;
		m_numPlayers = 0;
		SumoNet::NetMatchPlayer* players = m_players;
		for (int i = 4; i != 0; --i, ++players)
		{
			SumoNet::NetMatchPlayer& player = *players;
			player.m_name[0] = 0;
			player.m_onlineId.m_words[0] = 0;
			player.m_onlineId.m_words[1] = 0;
			player.m_onlineId.m_words[2] = 0;
			player.m_onlineId.m_words[3] = 0;
			player.m_id.m_uData = 0;
			player.m_character.m_data = 0;
			player.m_iVote = 0;
			player.m_iScore = 0;
			player.m_rankStats[0] = 0;
			player.m_rankStats[1] = 0;
			player.m_rankStats[2] = 0;
			player.m_rankStats[3] = 0;
			player.m_rankStats[4] = 0;
			player.m_stickers[0] = 0;
			player.m_stickers[1] = 0;
			player.m_stickers[2] = 0;
			player.m_rankingsReady = 0;
			player.m_talking &= ~NetMatchPlayer::kTalking_Microphone;
			player.m_talkTimer = 0;
		}
		m_flags.m_active = false;
		m_flags.m_lobbyReady = false;
		m_flags.m_lobbyReturn = false;
		m_flags.m_gameEnded = false;
		m_address.m_valid = 0;
		m_pfnDataChanged = 0;
		m_pDataChangedData = 0;
		m_unlockedCharacters = 0;
	}
}

// My peer's players are the match's locals: online ids (none when the first local is a guest), names,
// and the characters already chosen unless a round has started.
void __stdcall NetMatchPeer_SetLocals(SumoNet::NetMatchPeer* peer)
{
	peer->m_numPlayers = SumoNet::g_NetManager.GetMatch()->m_locals.m_count;
	for (unsigned char i = 0; i < peer->m_numPlayers; ++i)
	{
		SumoNet::NetLocals& locals = SumoNet::g_NetManager.GetMatch()->m_locals;
		SumoNet::NetMatchPlayer& player = peer->m_players[i];
		const SumoNet::NetLocalPlayer& local = locals.m_players[i];
		if ((locals.m_players[0].m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) != 0)
		{
			player.m_onlineId.m_words[0] = 0;
			player.m_onlineId.m_words[1] = 0;
			player.m_onlineId.m_words[2] = 0;
			player.m_onlineId.m_words[3] = 0;
		}
		else
		{
			memcpy(&player.m_onlineId, &local.m_data.m_userId, sizeof(player.m_onlineId));
		}
		strncpy_s(player.m_name, sizeof(player.m_name), (local.m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) != 0
			? local.m_data.m_guestName : local.m_data.m_name, sizeof(player.m_name));
		player.m_name[sizeof(player.m_name) - 1] = 0;
		if (local.m_character.IsInitialised() && !SumoNet::g_NetManager.GetMatch()->HasRoundStarted())
		{
			player.m_character.m_data = local.m_character.m_data;
		}
	}
}

// a peer is made empty; the address is not valid until one is given
namespace SumoNet
{
	NetMatchPeer::NetMatchPeer()
	{
		reset();
	}

	NetMatchPeer::~NetMatchPeer()
	{
		reset();
	}

	// A ping every quarter second while connecting, every second after; the sent time is kept by its id
	// to work out the latency from the answer.
	void NetMatchPeer::UpdatePing()
	{
		const int time = static_cast<int>(SumoNet::GetNetTime());
		const int index = m_pingIndex;
		const unsigned int sinceLast = time - m_pingTimes[index];
		const bool wait = m_connectionState == 0 ? sinceLast < 250 : sinceLast < 1000;
		if (wait)
		{
			return;
		}
		SumoNet::NetSizedOutPacket<4> packet;
		const unsigned int id = (m_pingIds[index] + 1) % 63;
		m_pingIndex = static_cast<unsigned char>((index + 1) % 16);
		m_pingTimes[m_pingIndex] = time;
		m_pingIds[m_pingIndex] = static_cast<unsigned char>(id);
		packet.Write(id, 6);
		send_packet(SumoNet::NetPacket::Type_Ping, &packet);
		RaceNetDebugPrintf("Sending ping id %d (time = %d)\n", id, time);
	}

	// A ping is answered with its id.
	void NetMatchPeer::ReadPing(SumoNet::NetInPacket& packet)
	{
		SumoNet::NetSizedOutPacket<4> ack;
		const int id = packet.Read(6);
		ack.Write(id, 6);
		send_packet(SumoNet::NetPacket::Type_PingReply, &ack);
		RaceNetDebugPrintf("Got Ping id %d Sending Ack\n", id);
	}

	// The answer to a ping: half the time it took, by the id's kept time, is the latency. While the
	// quality is unknown it takes three answers in a row under half a second to settle; after that the
	// latency is averaged with each new answer and gives the quality.
	void NetMatchPeer::ReadPingAck(SumoNet::NetInPacket& packet)
	{
		enum
		{
			kAcceptableLatency = 500,
			kPingsNeeded = 3,
			kQuality_Excellent = 1,
			kQuality_Good = 2,
			kQuality_Average = 3,
			kQuality_Bad = 4,
			kQuality_Droppable = 5
		};
		const unsigned int id = packet.Read(6);
		RaceNetDebugPrintf("Got Ping Ack id %d\n", id);
		int index = 0;
		while (m_pingIds[index] != id)
		{
			++index;
			if (index >= 16)
			{
				RaceNetDebugPrintf("NetMatchPeer: Warning, received unknown ping id %d\n", id);
				return;
			}
		}
		const int time = static_cast<int>(SumoNet::GetNetTime());
		int latency = (time - static_cast<int>(m_pingTimes[index])) / 2;
		if (latency == 0)
		{
			latency = 1;
		}
		RaceNetDebugPrintf("NetMatchPeer: Latency measurement of %d ms\n", latency);
		if (latency < 1)
		{
			return;
		}
		if (m_connectionState == 0)
		{
			m_latency = static_cast<unsigned short>(latency);
			if (static_cast<unsigned short>(latency) < kAcceptableLatency)
			{
				++m_goodPings;
			}
			else
			{
				m_goodPings = 0;
			}
			if (m_goodPings < kPingsNeeded)
			{
				return;
			}
			RaceNetDebugPrintf("NetMatchPeer: Multiple acceptable pings received. Setting peer quality.\n");
		}
		else if (m_latency == 0)
		{
			m_latency = static_cast<unsigned short>(latency);
		}
		else
		{
			m_latency = static_cast<unsigned short>((latency + m_latency) / 2);
		}
		int quality;
		if (m_latency >= kAcceptableLatency)
		{
			quality = kQuality_Droppable;
		}
		else if (m_latency >= 225)
		{
			quality = kQuality_Bad;
		}
		else if (m_latency >= 150)
		{
			quality = kQuality_Average;
		}
		else
		{
			quality = m_latency < 75 ? kQuality_Excellent : kQuality_Good;
		}
		if (quality == m_connectionState)
		{
			return;
		}
		m_connectionState = quality;
		const char* name = "UNKNOWN";
		switch (quality)
		{
		case kQuality_Excellent:
			name = "EXCELLENT";
			break;
		case kQuality_Good:
			name = "GOOD";
			break;
		case kQuality_Average:
			name = "AVERAGE";
			break;
		case kQuality_Bad:
			name = "BAD";
			break;
		case kQuality_Droppable:
			name = "DROPPABLE";
			break;
		}
		RaceNetDebugPrintf("Connection quality to %d changed to %s\n", m_id.m_uData >> 3, name);
	}

	// One property, or all of them, in the order WritePeerData wrote it.
	void NetMatchPeer::ReadPeerData(SumoNet::NetInPacket* packet)
	{
		if (packet == 0)
		{
			return;
		}
		const int type = packet->Read(4);
		if (Writes(type, kProperty_Private))
		{
			m_private = packet->Read(2);
		}
		if (Writes(type, kProperty_NumPlayers))
		{
			m_numPlayers = ReadPlayerCount(packet);
		}
		if (Writes(type, kProperty_Players))
		{
			ReadPlayers(*packet);
		}
		if (Writes(type, kProperty_Status))
		{
			m_status = packet->Read(4);
		}
		if (Writes(type, kProperty_Active))
		{
			m_flags.m_active = packet->Read(1) != 0;
		}
		if (Writes(type, kProperty_LobbyReturn))
		{
			m_flags.m_lobbyReturn = packet->Read(1) != 0;
		}
		if (Writes(type, kProperty_GameEnded))
		{
			m_flags.m_gameEnded = packet->Read(1) != 0;
		}
		if (Writes(type, kProperty_LobbyReady))
		{
			m_flags.m_lobbyReady = packet->Read(1) != 0;
		}
		if (Writes(type, kProperty_Character))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				unsigned char& data = m_players[i].m_character.m_data;
				data = static_cast<unsigned char>((data & ~NetCharacter::kCharacter_Initialised) | (packet->Read(1) & 1));
				if ((data & NetCharacter::kCharacter_Initialised) != 0)
				{
					data = static_cast<unsigned char>((packet->Read(7) << 1) | (data & NetCharacter::kCharacter_Initialised));
				}
			}
		}
		if (Writes(type, kProperty_Vote))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].m_iVote = packet->Read(2);
			}
		}
		if (Writes(type, kProperty_Score))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].m_iScore = packet->Read(16);
			}
		}
		if (Writes(type, kProperty_Stickers))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				packet->ReadBytes(m_players[i].m_stickers, 3);
			}
		}
		if (Writes(type, kProperty_RankStats))
		{
			for (int i = 0; i < m_numPlayers; ++i)
			{
				m_players[i].read_rankstats(*packet);
			}
		}
		if (Writes(type, kProperty_UnlockedCharacters))
		{
			m_unlockedCharacters = packet->Read(32);
		}
	}

	// This peer tells the one it is talking to, once, that it is leaving (a leave packet with no data), and is gone (kStatus_Gone).
	void NetMatchPeer::KickMe()
	{
		if (m_status == kStatus_Kicked || m_status == kStatus_Gone)
		{
			return;
		}
		SumoNet::NetSizedOutPacket<4> packet;
		send_packet(SumoNet::NetPacket::Type_Leave, &packet);
		flush_packet();
		const bool changed = m_status != kStatus_Gone;
		m_status = kStatus_Gone;
		if (changed)
		{
			PeerDataChanged(kProperty_Status);
		}
		RaceNetDebugPrintf("NetMatchPeer(): Ask %d-%s to kick me\n", m_id.m_uData >> 3, m_players[0].m_name);
	}
}
