#include "SlMemory/Common/SlMemory.h"
#include "NetLocals.h"
#include <string.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/NetUtilAppImpl.h"
#include "Libraries/SumoNet/SumoNet/SumoNetLocalSlots.h"

// the party member's name goes in the block the player uses
bool NetLocalPlayer_SetName(SumoNet::NetLocalPlayer* player, int member)
{
	const char* const name = PartyManager_GetMemberNameIfReady(member);
	int length = static_cast<int>(strlen(name));
	if ((player->m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) != 0)
	{
		if (length >= 0x1F)
		{
			length = 0x1F;
		}
		strncpy_s(&player->m_data.m_guestName[0], 0x20, name, length);
		player->m_data.m_guestName[length] = 0;
	}
	else
	{
		if (length >= 0x1F)
		{
			length = 0x1F;
		}
		strncpy_s(&player->m_data.m_name[0], 0x20, name, length);
		player->m_data.m_name[length] = 0;
	}
	return true;
}

namespace SumoNet
{
	// one player per pad, at most four; a player that is no guest goes before a guest in front
	bool NetLocals::Add(int padIndex, bool guest)
	{
		if (m_count >= 4)
		{
			RaceNetDebugPrintf("NetLocals: error adding local, no more space.\n");
			return false;
		}
		for (int i = 0; i < m_count; ++i)
		{
			if (m_players[i].m_padIndex == padIndex)
			{
				RaceNetDebugPrintf("NetLocals: error adding local, dulipcates are not allowed.\n");
				return false;
			}
		}
		NetLocalPlayer player;
		player.m_padIndex = static_cast<unsigned char>(padIndex);
		if (guest)
		{
			if (!SumoNet_FillGuestSlot(this, padIndex, &player))
			{
				RaceNetDebugPrintf("NetLocals: error adding local, failed to setup local.\n");
				return false;
			}
			player.m_flags |= NetLocalPlayer::kFlag_Guest;
		}
		else
		{
			if (!SumoNet_FillLocalSlot(&player, padIndex))
			{
				RaceNetDebugPrintf("NetLocals: error adding local, failed to setup local.\n");
				return false;
			}
			player.m_flags &= ~NetLocalPlayer::kFlag_Guest;
		}
		if (!NetLocalPlayer_SetName(&player, padIndex))
		{
			RaceNetDebugPrintf("NetLocals: error setting name, failed to setup local.\n");
			return false;
		}
		if (IsGuest(player))
		{
			if (m_count == 3 && IsGuest(0))
			{
				RaceNetDebugPrintf("NetLocals: error adding local, need at least one non guest user.\n");
				return false;
			}
			m_players[m_count] = player;
		}
		else if (m_count != 0 && IsGuest(0))
		{
			memmove(&m_players[1], &m_players[0], sizeof(m_players[0]) * 3);
			m_players[0] = player;
		}
		else
		{
			m_players[m_count] = player;
		}
		++m_count;
		return true;
	}

	int NetLocals::GetPadIndex(int slot) const
	{
		return m_players[slot].m_padIndex;
	}

	const NetBoardsUserId* NetLocals::GetPlayerDataA(int slot)
	{
		return &m_players[slot].m_data.m_userId;
	}

	const char* NetLocals::GetPlayerDataActive(int slot)
	{
		if ((m_players[slot].m_flags & NetLocalPlayer::kFlag_Guest) != 0)
		{
			return m_players[slot].m_data.m_guestName;
		}
		return m_players[slot].m_data.m_name;
	}

	int NetLocals::GetPlayerIndexFromPadIndex(int padIndex) const
	{
		const int count = m_count;
		for (int i = 0; i < count; ++i)
		{
			if (static_cast<int>(m_players[i].m_padIndex) == padIndex)
			{
				return i;
			}
		}
		return -1;
	}
}
