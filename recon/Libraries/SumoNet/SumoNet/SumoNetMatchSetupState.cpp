// Identifiers that are not from the matched symbols are
// descriptive guesses: m_playerIds, m_characters, the k* constants, IsInitialised, CharacterValue,
// NetCharacter::Read (named by this file's request), parameter and
// local names. The array bounds 10 and 1 come from the loop limits in IsPlayer; which of the two
// indices is the peer/slot and which the local user is inferred from those limits only.
// What the four property numbers mean is described by what ReadProperty does with each.
// The original has NetInPacket::Read(int), NetInPacket::ReadBool(), NetOutPacket::WriteBool(bool),
// the NetId and NetCharacter accessors, NetId::Write, NetCharacter::Write and NetCharacter::Read;
// they are written as calls or as the local helpers below.
#include "SlMemory/Common/SlMemory.h"
#include "HostManager.h"
#include "SumoNetCharacter.h"
#include "NetId.h"
#include "NetInPacket.h"
#include "NetMatchPeer.h"
#include "NetMatchSetupState.h"
#include "NetOutPacket.h"
#include "SumoNetSizedOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	namespace
	{
		const int kMaxSlots = 10;           // first index of both arrays
		const int kMaxLocalUsers = 1;       // second index of both arrays

		const int kPropertyIdBits = 2;      // bits the property number takes in a packet
		const int kSlotBits = 4;            // bits the first index takes in a packet
		const int kLocalUserBits = 1;       // bits the second index takes in a packet
		const int kPlayerIdBits = 16;

		// NetCharacter keeps "initialised" in bit 0 and the value in bits 1-7 (see
		// SumoNetCharacter.cpp). The console build has NetCharacter::IsInitialised; the test is spelled out here.
		inline bool IsInitialised(const NetCharacter& character)
		{
			return (character.m_data & 1) != 0;
		}

		inline unsigned int CharacterValue(const NetCharacter& character)
		{
			return static_cast<unsigned int>(character.m_data >> 1);
		}
	}

	bool NetMatchSetupState::IsPlayer(const NetId& id) const
	{
		int slot;
		int localUser;
		return IsPlayer(id, slot, localUser);
	}

	bool NetMatchSetupState::IsPlayer(const NetId& id, int& slot, int& localUser) const
	{
		if (id.m_uData == 0)
		{
			return false;
		}

		for (slot = 0; slot < kMaxSlots; ++slot)
		{
			for (localUser = 0; localUser < kMaxLocalUsers; ++localUser)
			{
				const unsigned short player = m_playerIds[slot][localUser].m_uData;
				if (player != 0 && player == id.m_uData)
				{
					return true;
				}
			}
		}
		return false;
	}

	bool NetMatchSetupState::IsHumanPlayer(int slot, int localUser) const
	{
		if (IsInitialised(m_characters[slot][localUser]))
		{
			return m_playerIds[slot][localUser].m_uData != 0;
		}
		return false;
	}

	bool NetMatchSetupState::IsComPlayer(int slot, int localUser) const
	{
		if (IsInitialised(m_characters[slot][localUser]))
		{
			return m_playerIds[slot][localUser].m_uData == 0;
		}
		return false;
	}

	const NetId& NetMatchSetupState::GetPlayerId(int slot, int localUser) const
	{
		return m_playerIds[slot][localUser];
	}

	const NetCharacter& NetMatchSetupState::GetCharacter(int slot, int localUser) const
	{
		return m_characters[slot][localUser];
	}

	void NetMatchSetupState::Write(NetOutPacket& packet) const
	{
		for (int slot = 0; slot < kMaxSlots; ++slot)
		{
			for (int localUser = 0; localUser < kMaxLocalUsers; ++localUser)
			{
				const NetCharacter& character = m_characters[slot][localUser];
				if (IsInitialised(character))
				{
					packet.WriteBool(true);
					m_playerIds[slot][localUser].Write(&packet);
					character.Write(&packet);
				}
				else
				{
					packet.WriteBool(false);
				}
			}
		}
	}

	void NetMatchSetupState::Read(NetInPacket& packet)
	{
		for (int slot = 0; slot < kMaxSlots; ++slot)
		{
			for (int localUser = 0; localUser < kMaxLocalUsers; ++localUser)
			{
				if (packet.ReadBool())
				{
					m_playerIds[slot][localUser].m_uData = static_cast<unsigned short>(packet.Read(kPlayerIdBits));
					m_characters[slot][localUser].Read(&packet);
				}
				else
				{
					m_playerIds[slot][localUser].m_uData = 0;
					m_characters[slot][localUser].m_data = 0;
				}
			}
		}
	}

	// Only the property number is written; whoever sends the property appends the indices and
	// the values that ReadProperty expects.
	void NetMatchSetupState::WriteProperty(unsigned int property, NetOutPacket& packet) const
	{
		packet.Write(property, kPropertyIdBits);
	}

	void NetMatchSetupState::ReadProperty(NetInPacket& packet)
	{
		const unsigned int property = packet.Read(kPropertyIdBits);
		const int slot = packet.Read(kSlotBits);
		const int localUser = packet.Read(kLocalUserBits);

		NetCharacter character;     // the byte starts as 0

		switch (property)
		{
		case kProperty_SetPlayer:
		{
			const unsigned short playerId = static_cast<unsigned short>(packet.Read(kPlayerIdBits));
			character.Read(&packet);
			m_playerIds[slot][localUser].m_uData = playerId;
			m_characters[slot][localUser] = character;
			break;
		}
		case kProperty_SetComPlayer:
			character.Read(&packet);
			m_playerIds[slot][localUser].m_uData = 0;
			m_characters[slot][localUser] = character;
			break;
		case kProperty_SetCharacter:
			character.Read(&packet);
			m_characters[slot][localUser] = character;
			break;
		case kProperty_ClearPlayer:
			m_playerIds[slot][localUser].m_uData = 0;
			m_characters[slot][localUser] = character;
			break;
		}
	}

	// The slot emptied; the host manager hears of it if it was in use.
	void NetMatchSetupState::ClearPlayer(int slot, int localUser)
	{
		const bool changed = m_playerIds[slot][localUser].m_uData != 0 || IsInitialised(m_characters[slot][localUser]);
		m_playerIds[slot][localUser].m_uData = 0;
		m_characters[slot][localUser].m_data = 0;
		if (changed)
		{
			NetSizedOutPacket<256> packet;
			packet.Write(slot, kSlotBits);
			packet.Write(localUser, kLocalUserBits);
			RaceNetDebugPrintf("Match Setup State Changed: Clear Player %d, %d\n", slot, localUser);
			m_pHostManager->StateChanged(kSlot, kProperty_ClearPlayer, &packet);
		}
	}

	int NetMatchSetupState::CalculateChecksum() const
	{
		int checksum = 0;
		for (int slot = 0; slot < kMaxSlots; ++slot)
		{
			for (int localUser = 0; localUser < kMaxLocalUsers; ++localUser)
			{
				const NetCharacter& character = m_characters[slot][localUser];
				if (IsInitialised(character))
				{
					checksum += m_playerIds[slot][localUser].m_uData + CharacterValue(character);
				}
			}
		}
		return checksum;
	}

// whether one of a peer's players plays in the setup (the setup state in ECX and the peer in EAX on the PC)
	bool NetMatchSetupState::IsPeerPlayerPresent(const SumoNet::NetMatchPeer* peer) const
	{
		const int count = peer->m_numPlayers;
		for (int i = 0; i < count; ++i)
		{
			int slot;
			int player;
			if (IsPlayer(peer->m_players[i].m_id, slot, player))
			{
				return true;
			}
		}
		return false;
	}

	// A change goes to the other members as state property 2: the place, the initialised bit
	// and the player id bits when there are any.
	void NetMatchSetupState::SetCharacter(int slot, int localUser, const NetCharacter& character)
	{
		NetCharacter& current = m_characters[slot][localUser];
		const bool same = current == character;
		current = character;
		if (!same)
		{
			NetSizedOutPacket<256> packet;
			packet.Write(slot, 4);
			packet.Write(localUser, 1);
			character.Write(&packet);
			RaceNetDebugPrintf("Match Setup State Changed: Set Character %d, %d\n", slot, localUser);
			m_pHostManager->StateChanged(kSlot, kProperty_SetCharacter, &packet);
		}
	}

	// A human joins the setup at the place: the id and character are stored, and a change goes to
	// the other members as state property 0.
	void NetMatchSetupState::SetHumanPlayer(int slot, int localUser, const NetId& id, const NetCharacter& character)
	{
		NetCharacter& current = m_characters[slot][localUser];
		const bool changed = m_playerIds[slot][localUser].m_uData != id.m_uData || !(current == character);
		m_playerIds[slot][localUser].m_uData = id.m_uData;
		current = character;
		if (changed)
		{
			NetSizedOutPacket<256> packet;
			packet.Write(slot, 4);
			packet.Write(localUser, 1);
			id.Write(&packet);
			character.Write(&packet);
			RaceNetDebugPrintf("Match Setup State Changed: Set Human Player %d, %d\n", slot, localUser);
			m_pHostManager->StateChanged(kSlot, kProperty_SetPlayer, &packet);
		}
	}

	// A computer player takes the place: no id, only the character; a changed character goes to the
	// other members as state property 1.
	void NetMatchSetupState::SetComPlayer(int slot, int localUser, const NetCharacter& character)
	{
		NetCharacter& current = m_characters[slot][localUser];
		const bool same = current == character;
		m_playerIds[slot][localUser].m_uData = 0;
		current = character;
		if (!same)
		{
			NetSizedOutPacket<256> packet;
			packet.Write(slot, 4);
			packet.Write(localUser, 1);
			character.Write(&packet);
			RaceNetDebugPrintf("Match Setup State Changed: Set Com Player %d, %d\n", slot, localUser);
			m_pHostManager->StateChanged(kSlot, kProperty_SetComPlayer, &packet);
		}
	}
}
