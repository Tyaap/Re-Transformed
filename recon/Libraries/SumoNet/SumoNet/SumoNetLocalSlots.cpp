#include "Libraries/SumoNet/SumoNet/SumoNetLocalSlots.h"
#include "SlMemory/Common/SlMemory.h"
#include "NetLocals.h"
#include "steam_api.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

namespace
{
	// the Steam persona name (at most 0x1F characters), else the Windows user name, then "(n)"
	// for a second player of the machine, the whole kept within 0x20 bytes
	void FillPlayerName(char* name, unsigned int index)
	{
		bool named = false;
		if (SteamFriends() != 0 && SteamFriends()->GetPersonaName() != 0)
		{
			// a min of the length: the name is read and measured again when it fits
			const size_t length = 0x1F < strlen(SteamFriends()->GetPersonaName()) ? 0x1F : strlen(SteamFriends()->GetPersonaName());
			strncpy(name, SteamFriends()->GetPersonaName(), length);
			named = true;
		}
		if (!named)
		{
			DWORD size = 0x20;
			GetUserNameA(name, &size);
		}
		name[0x1F] = '\0';
		if (index != 0)
		{
			char suffix[0x10];
			sprintf_s(suffix, sizeof(suffix), "(%d)", index);
			size_t at = strlen(name);
			if (0x1C <= at)
			{
				at = 0x1C;
			}
			name[at] = suffix[0];
			name[at + 1] = suffix[1];
			name[at + 2] = suffix[2];
			name[at + 3] = '\0';
		}
	}
}

// a local player's slot (in EDI): its pad, Steam id and name
bool SumoNet_FillLocalSlot(SumoNet::NetLocalPlayer* slot, unsigned int index)
{
	memset(slot, 0, sizeof(*slot));
	slot->m_padIndex = static_cast<unsigned char>(index);
	if (SteamUser() != 0)
	{
		slot->m_data.m_userId.m_steamId = SteamUser()->GetSteamID().ConvertToUint64();
		slot->m_data.m_userId.m_bytes[8] = static_cast<unsigned char>(index);
	}
	FillPlayerName(slot->m_data.m_name, index);
	return true;
}

// a guest's slot: its pad, name and whether somebody local came before it
bool SumoNet_FillGuestSlot(const SumoNet::NetLocals* locals, int index, SumoNet::NetLocalPlayer* slot)
{
	memset(slot, 0, sizeof(*slot));
	slot->m_padIndex = static_cast<unsigned char>(index);
	FillPlayerName(slot->m_data.m_guestName, index);
	slot->m_data.m_guest = locals->m_count != 0;
	return true;
}
