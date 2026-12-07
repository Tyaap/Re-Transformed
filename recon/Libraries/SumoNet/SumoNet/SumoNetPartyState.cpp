// The party: up to four players {address (a valid byte and 8 address bytes), id},
// 0x18 bytes each, their count, and the host's address (a flag and 8 bytes). Packets carry the count
// in 2 bits, then per player the 8 address bytes, the id and (by the loop) the host block; property
// packets add (0), remove (1) or set the host (2). The two callbacks (with their data words) hear
// about added and removed players.
// kPlayer_* and the callback names are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetAddr.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "SumoNetPartyState.h"
#include "SumoNetSizedOutPacket.h"
#include "HostManager.h"
#include "NetMatchSetupState.h"
#include "SumoNetCharacter.h"
#include "NetId.h"
#include "NetMatchPeer.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	namespace
	{
		const int kCountBits = 2;
		const int kByteBits = 8;

		void ReadAddress(NetAddr& address, NetInPacket& packet)
		{
			address.Read(&packet);
		}

		void ReadHost(NetPartyState* state, NetInPacket& packet)
		{
			state->m_hasMatch = packet.Read(1) != 0;
			if (state->m_hasMatch)
			{
				for (int i = 0; i < 8; ++i)
				{
					state->m_matchId.m_bytes[i] = static_cast<unsigned char>(packet.Read(kByteBits));
				}
			}
		}
	}

	// nothing to release (the players are destroyed with the vector destructor).
	NetPartyState::PlayerData::PlayerData()
	{
	}

	NetPartyState::NetPartyState()
	{
		m_numPlayers = 0;
		m_onPlayerAdded = 0;
		m_onPlayerAddedData = 0;
		m_onPlayerRemoved = 0;
		m_onPlayerRemovedData = 0;
		for (int i = 0; i < MAX_PLAYERS; ++i)
		{
			m_players[i].m_address.m_valid = 0;
			m_players[i].m_id = -1;
		}
		m_hasMatch = 0;
	}

	NetPartyState::PlayerData::~PlayerData()
	{
	}

	void NetPartyState::AddPlayerToParty(const NetAddr& address, const int& id)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			if (m_players[i].m_id == id)
			{
				return;
			}
		}
		m_players[m_numPlayers].m_address = address;
		m_players[m_numPlayers].m_id = id;
		++m_numPlayers;
	}

	// the last player moves into the removed one's place
	void NetPartyState::RemovePlayerFromParty(const int& id)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			if (m_players[i].m_id == id)
			{
				--m_numPlayers;
				m_players[i] = m_players[m_numPlayers];
				m_players[m_numPlayers].m_address.m_valid = 0;
				m_players[m_numPlayers].m_id = -1;
				return;
			}
		}
	}

	void NetPartyState::Write(NetOutPacket& packet) const
	{
		packet.Write(m_numPlayers, kCountBits);
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			m_players[i].m_address.Write(&packet);
			packet.Write(static_cast<unsigned int>(m_players[i].m_id), kByteBits);
			packet.WriteBool(m_hasMatch != 0);
			if (m_hasMatch != 0)
			{
				packet.WriteBytes(m_matchId.m_bytes, 8);
			}
		}
	}

	// each listed player is added (unless known) and reported, followed by the host block
	void NetPartyState::Read(NetInPacket& packet)
	{
		for (int count = packet.Read(kCountBits); count != 0; --count)
		{
			NetAddr address;
			ReadAddress(address, packet);
			int id = packet.Read(kByteBits);
			AddPlayerToParty(address, id);
			m_onPlayerAdded(address, id, m_onPlayerAddedData);
			ReadHost(this, packet);
		}
	}

	void NetPartyState::ReadProperty(NetInPacket& packet)
	{
		const unsigned int property = static_cast<unsigned int>(packet.Read(kCountBits));
		switch (property)
		{
		case kProperty_Add:
		{
			NetAddr address;
			address.m_valid = 0;
			ReadAddress(address, packet);
			int id = packet.Read(kByteBits);
			AddPlayerToParty(address, id);
			m_onPlayerAdded(address, id, m_onPlayerAddedData);
			break;
		}
		case kProperty_Remove:
		{
			int id = packet.Read(kByteBits);
			RemovePlayerFromParty(id);
			m_onPlayerRemoved(id, m_onPlayerRemovedData);
			break;
		}
		case kProperty_Match:
		{
			ReadHost(this, packet);
			break;
		}
		}
	}

	// the players' ids and the host flag
	int NetPartyState::CalculateChecksum() const
	{
		int sum = 0;
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			sum += m_players[i].m_id;
		}
		return static_cast<int>(m_hasMatch) + sum;
	}

	// a valid address and its 8 bytes from a packet
	void NetAddr::Read(NetInPacket* packet)
	{
		m_valid = 1;
		for (int i = 0; i < 8; ++i)
		{
			m_id.m_bytes[i] = static_cast<unsigned char>(packet->Read(kByteBits));
		}
	}

	// both valid and the same id
	bool NetAddr::operator==(const NetAddr& other) const
	{
		return m_valid != 0 && other.m_id.m_steamId == m_id.m_steamId;
	}

	// the address's 8 bytes to a packet
	void NetAddr::Write(NetOutPacket* packet) const
	{
		for (int i = 0; i < 8; ++i)
		{
			packet->Write(m_id.m_bytes[i], kByteBits);
		}
	}

	// An unknown player joins: state property 0 carries the id to the other members, then the
	// added callback hears about it.
	void NetPartyState::AddPlayer(const NetAddr& address, const int& id)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			if (m_players[i].m_id == id)
			{
				return;
			}
		}
		AddPlayerToParty(address, id);
		NetSizedOutPacket<256> packet;
		packet.Write(id, kByteBits);
		RaceNetDebugPrintf("Party State Changed: Add Player.\n");
		m_pHostManager->StateChanged(kSlot, kProperty_Add, &packet);
		m_onPlayerAdded(address, id, m_onPlayerAddedData);
	}

	// The party's match; a change goes out to the other members as state property 2.
	void NetPartyState::SetMatch(const SumoNet::NetMatchId& match)
	{
		const bool changed = m_hasMatch == 0 || m_matchId.m_low != match.m_low || m_matchId.m_high != match.m_high;
		m_hasMatch = 1;
		m_matchId.m_low = match.m_low;
		m_matchId.m_high = match.m_high;
		if (changed)
		{
			NetSizedOutPacket<256> packet;
			packet.WriteBool(true);
			packet.WriteBytes(m_matchId.m_bytes, 8);
			RaceNetDebugPrintf("Party State Changed: Set Match.\n");
			m_pHostManager->StateChanged(kSlot, kProperty_Match, &packet);
		}
	}

	namespace
	{
		const int kPropertyIdBits = 2;      // bits the property number takes in a packet
	}

// 0x0047E280 folded into SumoNet::NetMatchSetupState::WriteProperty on PC (identical code)
	void NetPartyState::WriteProperty(unsigned int property, NetOutPacket& packet) const
	{
		packet.Write(property, kPropertyIdBits);
	}
}
