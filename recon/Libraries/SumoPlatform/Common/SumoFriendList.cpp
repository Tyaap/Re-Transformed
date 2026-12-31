#include "SumoFriendList.h"
#include "SlMemory/Common/SlMemory.h"
#include "SumoFriend.h"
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

SumoFriend::SumoFriend() : m_id("NOT_SET", 128), m_name("NOT_SET", 512), m_isOnline(0), m_unknown54(0)
{
}

SumoFriend::~SumoFriend()
{
}

int SumoFriend_AllocateArray(SumoFriend** records)
{
	*records = new SumoFriend[100];
	int result = 6;
	if (*records != 0)
	{
		result = 0;
	}
	return result;
}

// Reading the list: up to 100 of the player's Steam friends go into the records, and the list
// points at them.
int SumoFriendList_Platform_Repopulate(SumoFriend** records, std::vector<void*>& friends)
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
		SumoFriend* const record = &(*records)[i];
		record->m_id = SteamFriends()->GetFriendPersonaName(id);
		record->m_isOnline = online;
		friends.push_back(record);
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
			result = SumoFriendList_Platform_Repopulate(&m_pRecords, m_friends);
		}
	}
	m_lock.Lock();
	m_refreshRequested = 0;
	m_refreshing = 0;
	m_lock.Unlock();
	return result;
}
