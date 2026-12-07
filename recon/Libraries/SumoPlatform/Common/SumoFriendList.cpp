#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "SlMemory/Common/SlMemory.h"
#include "SumoFriendRecord.h"
#include "steam_api.h"

class CSteamID;

SumoFriendList::~SumoFriendList()
{
}

int SumoFriendList::Repopulate()
{
	m_lock.Lock();
	m_refreshing = 1;
	m_refreshRequested = 1;
	m_lock.Unlock();
	return 0;
}

SumoFriendRecord::SumoFriendRecord() : m_id("NOT_SET", 0x80), m_name("NOT_SET", 0x200), m_isOnline(0), m_unknown54(0)
{
}

SumoFriendRecord::~SumoFriendRecord()
{
}

int SumoFriendRecord_AllocateArray(SumoFriendRecord** records)
{
	*records = new SumoFriendRecord[100];
	int result = 6;
	if (*records != 0)
	{
		result = 0;
	}
	return result;
}

// Reading the list: up to 100 of the player's Steam friends go into the records, and the list
// points at them.
int SumoFriendList_ReadSteamFriends(SumoFriendRecord** records, ::std::vector<void*>& friends)
{
	int count = SteamFriends()->GetFriendCount(k_EFriendFlagImmediate);
	if (count > 100)
	{
		count = 100;
	}
	else if (count < 1)
	{
		return 2;
	}
	for (int i = 0; i < count; ++i)
	{
		const CSteamID id = SteamFriends()->GetFriendByIndex(i, k_EFriendFlagImmediate);
		int online = 0;
		if (SteamFriends()->GetFriendPersonaState(id) == k_EPersonaStateOnline)
		{
			online = 1;
		}
		SumoFriendRecord* const record = &(*records)[i];
		record->m_id = SteamFriends()->GetFriendPersonaName(id);
		record->m_isOnline = online;
		void* const entry = record;
		friends.push_back(entry);
	}
	return 0;
}

int SumoFriendList::Int_Repopulate()
{
	int result = m_refreshRequested == 0 ? 2 : 0;
	m_friends.clear();
	m_friends.reserve(100);
	if (result == 0)
	{
		if (SteamFriends() == 0)
		{
			result = 2;
		}
		else
		{
			result = SumoFriendList_ReadSteamFriends(&m_pRecords, m_friends);
		}
	}
	m_lock.Lock();
	m_refreshRequested = 0;
	m_refreshing = 0;
	m_lock.Unlock();
	return result;
}
