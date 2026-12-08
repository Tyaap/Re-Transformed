#include "SlMemory/Common/SlMemory.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include "NetMatchPlayer.h"
#include "NetMatchSetupState.h"
#include "SumoNetMatchRosterGenerator.h"
#include "HostManager.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/NetUtilAppImpl.h"

namespace SumoNet
{
	// each human of the setup follows the character its player has picked
	void NetMatchRosterGenerator::UpdateHumanCharacters()
	{
		for (int row = 0; row < m_maxHumans; ++row)
		{
			for (int column = 0; column < m_playersPerTeam; ++column)
			{
				if (m_pSetupState->IsHumanPlayer(row, column))
				{
					const NetMatchPlayer* const player = m_pMatch->GetPlayer(m_pSetupState->GetPlayerId(row, column));
					if (player != 0)
					{
						m_pSetupState->SetCharacter(row, column, player->GetCharacter());
					}
				}
			}
		}
	}

	// A team with room comes first: one with a character already and a user without one (or without a
	// player id); otherwise an empty team.
	bool NetMatchRosterGenerator::FindFreeSlot(int& slot, int& localUser) const
	{
		const int numSlots = m_maxHumans;
		for (slot = 0; slot < numSlots; ++slot)
		{
			const int numUsers = m_playersPerTeam;
			for (int user = 0; user < numUsers; ++user)
			{
				if (m_pSetupState->m_characters[slot][user].IsInitialised())
				{
					for (localUser = 0; localUser < numUsers; ++localUser)
					{
						if (!m_pSetupState->m_characters[slot][localUser].IsInitialised())
						{
							return true;
						}
						if (m_pSetupState->m_characters[slot][localUser].IsInitialised()
							&& !m_pSetupState->m_playerIds[slot][localUser].IsInitialised())
						{
							return true;
						}
					}
					break;
				}
			}
		}
		for (slot = 0; slot < numSlots; ++slot)
		{
			bool empty = true;
			const int numUsers = m_playersPerTeam;
			for (localUser = 0; localUser < numUsers; ++localUser)
			{
				if (m_pSetupState->m_characters[slot][localUser].IsInitialised())
				{
					empty = false;
				}
			}
			if (empty)
			{
				localUser = 0;
				return true;
			}
		}
		return false;
	}

	int NetMatchRosterGenerator::GetNumComsInSetup() const
	{
		int count = 0;
		for (int row = 0; row < m_maxHumans; ++row)
		{
			for (int column = 0; column < m_playersPerTeam; ++column)
			{
				if (m_pSetupState->IsComPlayer(row, column))
				{
					++count;
				}
			}
		}
		return count;
	}

	// Moves slot and localUser on to the next place of the setup holding this character; false at
	// the end.
	bool NetMatchRosterGenerator::FindCharacterInSetup(const NetCharacter& character, int& slot, int& localUser) const
	{
		const int numSlots = m_maxHumans;
		for (; slot < numSlots; ++slot, localUser = 0)
		{
			const int numUsers = m_playersPerTeam;
			for (; localUser < numUsers; ++localUser)
			{
				const NetCharacter& other = m_pSetupState->m_characters[slot][localUser];
				if (other.IsInitialised() && character == other)
				{
					return true;
				}
			}
		}
		return false;
	}

	void NetMatchRosterGenerator::GetFreeCharacters(const NetMatchPeer* peer, bool includeComs, const NetCharacter** characters, int* count) const
	{
		*count = 0;
		if (characters == 0)
		{
			return;
		}
		bool used[64];
		memset(used, 0, sizeof(used));
		for (int row = 0; row < m_maxHumans; ++row)
		{
			for (int column = 0; column < m_playersPerTeam; ++column)
			{
				const NetCharacter& held = m_pSetupState->m_characters[row][column];
				if (held.IsInitialised() && (includeComs || (held.IsInitialised() && m_pSetupState->m_playerIds[row][column].m_uData != 0)))
				{
					SetUsedFlagOnce(used, held);
				}
			}
		}
		unsigned int unlocked = 0xFFFFFFFF;
		if (peer != 0)
		{
			unlocked = peer->m_unlockedCharacters;
			if (unlocked == 0)
			{
				RaceNetDebugPrintf("WARNING: No unlocked peer characters. Reverting to all.\n");
				unlocked = 0xFFFFFFFF;
			}
		}
		for (int i = 0; i < m_numRosterChars; ++i)
		{
			if (!used[i] && (unlocked & (1u << i)) != 0)
			{
				characters[*count] = &m_rosterChars[i];
				++*count;
			}
		}
		for (int i = 0; i < *count; ++i)
		{
			const unsigned int other = Net_GetRandInt() % static_cast<unsigned int>(*count);
			const NetCharacter* const swap = characters[other];
			characters[other] = characters[i];
			characters[i] = swap;
		}
	}

	// marks the first unused roster character equal to the character as used
	void NetMatchRosterGenerator::SetUsedFlagOnce(bool* used, const NetCharacter& character) const
	{
		for (int i = 0; i < m_numRosterChars; ++i)
		{
			if (!used[i] && m_rosterChars[i] == character)
			{
				used[i] = true;
				return;
			}
		}
	}

	namespace
	{
		// the other player of a peer that brought two; none for a lone player
		unsigned short PartnerId(const NetMatchPeer* peer, int index)
		{
			if (peer->m_numPlayers == 1)
			{
				return 0;
			}
			return peer->m_players[index == 0 ? 1 : 0].m_id.m_uData;
		}
	}

	// Where a peer's player goes: beside its partner in co-op, otherwise the first free place. A
	// player with a character the setup already gives to a human gets none unless anyCharacter.
	bool NetMatchRosterGenerator::FindPlayerSpace(const NetMatchPeer* peer, int index, int& slot, int& localUser, bool anyCharacter) const
	{
		if (!anyCharacter)
		{
			const NetCharacter& character = peer->m_players[index].m_character;
			if (!character.IsInitialised())
			{
				return false;
			}
			const unsigned char coOpType = static_cast<unsigned char>(m_coOpType);
			if (coOpType == 1)
			{
				NetId partner;
				partner.m_uData = PartnerId(peer, index);
				if (partner.m_uData != 0 && m_pSetupState->IsPlayer(partner, slot, localUser))
				{
					localUser ^= 1;
					return true;
				}
			}
			if (!m_flag && static_cast<unsigned int>(character.m_data >> 1) != static_cast<unsigned int>(m_rosterExtra))
			{
				slot = 0;
				localUser = 0;
				if (FindCharacterInSetup(character, slot, localUser) && !m_pSetupState->IsComPlayer(slot, localUser))
				{
					return false;
				}
			}
			if (coOpType == 2)
			{
				return FindFreeSlot(slot, localUser);
			}
		}
		if (static_cast<unsigned char>(m_coOpType) != 2)
		{
			const int numSlots = m_maxHumans;
			const int numUsers = m_playersPerTeam;
			for (slot = 0; slot < numSlots; ++slot)
			{
				for (localUser = 0; localUser < numUsers; ++localUser)
				{
					const NetCharacter& held = m_pSetupState->m_characters[slot][localUser];
					if (!held.IsInitialised())
					{
						return true;
					}
					if (held.IsInitialised() && m_pSetupState->m_playerIds[slot][localUser].m_uData == 0)
					{
						return true;
					}
				}
			}
		}
		return false;
	}

	// One round of building: the state changes go out together.
	void NetMatchRosterGenerator::GenerateRoster(bool force)
	{
		m_pMatch->m_hostManager.StartStateBuffer(SumoNet::NetMatchSetupState::kSlot);
		ClearErroneousSlots(force);
		if (force)
		{
			ForceUnselectedHumans();
		}
		else
		{
			UpdateHumanCharacters();
		}
		AddHumanPlayers();
		AddComPlayers();
		SortPlayers();
		m_pMatch->m_hostManager.FlushStateBuffer(SumoNet::NetMatchSetupState::kSlot);
	}

	// Empties every place that no longer makes sense: outside the setup, humans who left or (unless
	// forced) have no character, too many humans, computers when none are allowed, split co-op
	// partners, repeated characters, and anything after the first gap.
	void NetMatchRosterGenerator::ClearErroneousSlots(bool force)
	{
		for (int slot = 0; slot < 10; ++slot)
		{
			for (int localUser = m_playersPerTeam; localUser < 1; ++localUser)
			{
				m_pSetupState->ClearPlayer(slot, localUser);
			}
		}
		for (int slot = m_maxHumans; slot < 10; ++slot)
		{
			for (int localUser = 0; localUser < 1; ++localUser)
			{
				m_pSetupState->ClearPlayer(slot, localUser);
			}
		}

		for (int slot = 0; slot < m_maxHumans; ++slot)
		{
			for (int localUser = 0; localUser < m_playersPerTeam; ++localUser)
			{
				if (m_pSetupState->IsHumanPlayer(slot, localUser))
				{
					const NetId id = m_pSetupState->m_playerIds[slot][localUser];
					const NetMatchPlayer* const player = m_pMatch->GetPlayer(id);
					if (player == 0)
					{
						m_pSetupState->ClearPlayer(slot, localUser);
					}
					else
					{
						const NetMatchPeer* const peer = m_pMatch->GetPeer(id);
						if (peer->m_status == SumoNet::NetMatchPeer::kStatus_Kicked ||
							peer->m_status == SumoNet::NetMatchPeer::kStatus_Gone || (!force && !player->m_character.IsInitialised()))
						{
							m_pSetupState->ClearPlayer(slot, localUser);
						}
					}
				}
			}
		}

		int excess = m_pSetupState->GetHumanPlayerNumber() - m_maxPlayers;
		for (int slot = 9; slot >= 0; --slot)
		{
			if (excess > 0 && m_pSetupState->IsHumanPlayer(slot, 0))
			{
				m_pSetupState->ClearPlayer(slot, 0);
				--excess;
			}
		}

		for (int slot = 0; slot < m_maxHumans; ++slot)
		{
			for (int localUser = 0; localUser < m_playersPerTeam; ++localUser)
			{
				if (m_pSetupState->IsComPlayer(slot, localUser) && m_maxComs == 0)
				{
					m_pSetupState->ClearPlayer(slot, localUser);
				}
			}
		}

		if (static_cast<unsigned char>(m_coOpType) == 1)
		{
			for (int peerIndex = 0; peerIndex < m_pMatch->m_numPeers; ++peerIndex)
			{
				const NetMatchPeer* const peer = m_pMatch->m_pPeers[peerIndex];
				for (int i = 0; i < peer->m_numPlayers; ++i)
				{
					int slot;
					int localUser;
					if (m_pSetupState->IsPlayer(peer->m_players[i].m_id, slot, localUser))
					{
						NetId partner;
						partner.m_uData = PartnerId(peer, i);
						int partnerSlot;
						int partnerUser;
						if (partner.m_uData != 0 && m_pSetupState->IsPlayer(partner, partnerSlot, partnerUser) && slot != partnerSlot)
						{
							m_pSetupState->ClearPlayer(partnerSlot, partnerUser);
						}
					}
				}
			}
		}

		if (!m_flag)
		{
			for (int slot = 0; slot < m_maxHumans; ++slot)
			{
				for (int localUser = 0; localUser < m_playersPerTeam; ++localUser)
				{
					const NetCharacter& held = m_pSetupState->m_characters[slot][localUser];
					if (held.IsInitialised() && static_cast<unsigned int>(held.m_data >> 1) != static_cast<unsigned int>(m_rosterExtra))
					{
						int otherSlot = slot;
						int otherUser = localUser + 1;
						if (FindCharacterInSetup(held, otherSlot, otherUser))
						{
							m_pSetupState->ClearPlayer(otherSlot, otherUser);
						}
					}
				}
			}
		}

		bool gap = false;
		for (int slot = 0; slot < m_maxHumans; ++slot)
		{
			for (int localUser = 0; localUser < m_playersPerTeam; ++localUser)
			{
				if (gap)
				{
					m_pSetupState->ClearPlayer(slot, localUser);
				}
				else if (!m_pSetupState->m_characters[slot][localUser].IsInitialised())
				{
					gap = true;
				}
			}
		}
	}

	// Players who chose nothing when the time ran out get a free character; a computer holding that
	// character gives it up.
	void NetMatchRosterGenerator::ForceUnselectedHumans()
	{
		int missing = m_maxPlayers - m_pSetupState->GetHumanPlayerNumber();
		if (missing == 0)
		{
			return;
		}
		for (int peerIndex = 0; peerIndex < m_pMatch->m_numPeers; ++peerIndex)
		{
			const NetMatchPeer* const peer = m_pMatch->m_pPeers[peerIndex];
			int count = 0;
			const NetCharacter* characters[64];
			GetFreeCharacters(peer, false, characters, &count);
			if (peer->m_status < SumoNet::NetMatchPeer::kStatus_Waiting)
			{
				RaceNetDebugPrintf("Warning: Not selecting a character for peer %d as they haven't joined yet.\n", peerIndex);
			}
			else
			{
				for (int i = 0; i < peer->m_numPlayers; ++i)
				{
					const NetId& id = peer->m_players[i].m_id;
					int foundSlot;
					int foundUser;
					int slot;
					int localUser;
					if (!m_pSetupState->IsPlayer(id, foundSlot, foundUser) && FindPlayerSpace(peer, i, slot, localUser, true) &&
						i < count && characters[i] != 0)
					{
						int heldSlot = 0;
						int heldUser = 0;
						if (FindCharacterInSetup(*characters[i], heldSlot, heldUser) && m_pSetupState->IsComPlayer(heldSlot, heldUser))
						{
							m_pSetupState->ClearPlayer(heldSlot, heldUser);
						}
						m_pSetupState->SetHumanPlayer(slot, localUser, id, *characters[i]);
						if (--missing == 0)
						{
							return;
						}
					}
				}
			}
		}
	}

	// Every joined peer's players who are not in the setup yet get a place; in team play a team with
	// no humans is emptied for them.
	void NetMatchRosterGenerator::AddHumanPlayers()
	{
		int missing = m_maxPlayers - m_pSetupState->GetHumanPlayerNumber();
		if (missing == 0)
		{
			return;
		}
		for (int peerIndex = 0; peerIndex < m_pMatch->m_numPeers; ++peerIndex)
		{
			const NetMatchPeer* const peer = m_pMatch->m_pPeers[peerIndex];
			if (peer->m_status > SumoNet::NetMatchPeer::kStatus_Joining)
			{
				for (int i = 0; i < peer->m_numPlayers; ++i)
				{
					const SumoNet::NetMatchPlayer& player = peer->m_players[i];
					int foundSlot;
					int foundUser;
					if (!m_pSetupState->IsPlayer(player.m_id, foundSlot, foundUser))
					{
						int slot;
						int localUser;
						bool found = FindPlayerSpace(peer, i, slot, localUser, false);
						if (!found && static_cast<unsigned char>(m_coOpType) == 2)
						{
							for (slot = 0; slot < m_maxHumans && !found; ++slot)
							{
								bool noHumans = true;
								for (localUser = 0; localUser < m_playersPerTeam; ++localUser)
								{
									if (m_pSetupState->IsHumanPlayer(slot, localUser))
									{
										noHumans = false;
									}
								}
								if (noHumans)
								{
									for (localUser = 0; localUser < m_playersPerTeam; ++localUser)
									{
										m_pSetupState->ClearPlayer(slot, localUser);
									}
									localUser = 0;
									found = true;
									break;
								}
							}
						}
						if (found)
						{
							m_pSetupState->SetHumanPlayer(slot, localUser, player.m_id, player.m_character);
							if (--missing == 0)
							{
								return;
							}
						}
					}
				}
			}
		}
	}

	// Empty places take computers with free characters, up to the limit of computers. In team play
	// a team that is not empty just uses the next one; otherwise the free characters are searched
	// while the setup has any occupied place, which leaves none for this place.
	void NetMatchRosterGenerator::AddComPlayers()
	{
		int count = 0;
		const NetCharacter* characters[64];
		GetFreeCharacters(0, true, characters, &count);
		int added = 0;
		for (int slot = 0; slot < m_maxHumans; ++slot)
		{
			for (int localUser = 0; localUser < m_playersPerTeam; ++localUser)
			{
				if (added >= count || GetNumComsInSetup() >= m_maxComs)
				{
					continue;
				}
				if (static_cast<unsigned char>(m_coOpType) == 2)
				{
					const int numUsers = m_playersPerTeam;
					bool teamUsed = false;
					for (int column = 0; column < numUsers && !teamUsed; ++column)
					{
						teamUsed = m_pSetupState->m_characters[slot][column].IsInitialised();
					}
					if (!teamUsed)
					{
						int pick = added;
						bool occupied = true;
						while (occupied)
						{
							occupied = false;
							int column = 0;
							for (int row = 0; row < m_maxHumans && !occupied; ++row)
							{
								for (; column < numUsers && !occupied; ++column)
								{
									occupied = m_pSetupState->m_characters[row][column].IsInitialised();
								}
							}
							if (occupied && ++pick >= count)
							{
								break;
							}
						}
						if (occupied)
						{
							continue;
						}
						const NetCharacter* const character = characters[pick];
						characters[added] = character;
						characters[pick] = character;
					}
				}
				if (!m_pSetupState->m_characters[slot][localUser].IsInitialised())
				{
					m_pSetupState->SetComPlayer(slot, localUser, *characters[added]);
					++added;
				}
			}
		}
	}

	// A bubble sort of the places: humans first by age of id (ids wrap, so differences decide), then
	// computers, then the empty places. Two neighbours trade places by being cleared and set again.
	void NetMatchRosterGenerator::SortPlayers()
	{
		for (int pass = 0; pass < m_maxHumans; ++pass)
		{
			for (int slot = 0; slot < m_maxHumans - 1; ++slot)
			{
				const NetId& firstId = m_pSetupState->m_playerIds[slot][0];
				const NetId& secondId = m_pSetupState->m_playerIds[slot + 1][0];
				const NetCharacter& first = m_pSetupState->m_characters[slot][0];
				const NetCharacter& second = m_pSetupState->m_characters[slot + 1][0];
				const bool firstHuman = first.IsInitialised() && firstId.m_uData != 0;
				const bool secondHuman = second.IsInitialised() && secondId.m_uData != 0;
				bool swap = (!first.IsInitialised() && second.IsInitialised()) || (!firstHuman && secondHuman);
				if (!swap && firstHuman && secondHuman)
				{
					int difference = static_cast<int>(secondId.m_uData) - static_cast<int>(firstId.m_uData);
					if (difference < -0x8000)
					{
						difference += 0x10000;
					}
					else if (difference > 0x8000)
					{
						difference -= 0x10000;
					}
					swap = difference < 0;
				}
				if (swap)
				{
					NetId movedFirstId;
					NetId movedSecondId;
					movedFirstId.m_uData = 0;
					movedSecondId.m_uData = 0;
					NetCharacter movedFirst;
					NetCharacter movedSecond;
					movedFirst.m_data = 0;
					movedSecond.m_data = 0;
					if (first.IsInitialised())
					{
						movedFirst = first;
						if (firstHuman)
						{
							movedFirstId = firstId;
						}
					}
					if (second.IsInitialised())
					{
						movedSecond = second;
						if (secondHuman)
						{
							movedSecondId = secondId;
						}
					}
					m_pSetupState->ClearPlayer(slot, 0);
					m_pSetupState->ClearPlayer(slot + 1, 0);
					if (movedFirst.IsInitialised())
					{
						if (movedFirstId.m_uData == 0)
						{
							m_pSetupState->SetComPlayer(slot + 1, 0, movedFirst);
						}
						else
						{
							m_pSetupState->SetHumanPlayer(slot + 1, 0, movedFirstId, movedFirst);
						}
					}
					if (movedSecond.IsInitialised())
					{
						if (movedSecondId.m_uData == 0)
						{
							m_pSetupState->SetComPlayer(slot, 0, movedSecond);
						}
						else
						{
							m_pSetupState->SetHumanPlayer(slot, 0, movedSecondId, movedSecond);
						}
					}
				}
			}
		}
	}
}
