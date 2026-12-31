#pragma once
#include "SlCore/Common/SlMutex.h"
#include "vector"
#include "SumoFriend.h"

class SumoFriend;

class SumoUser;

class SumoFriendList
{
public:
	int Int_Repopulate();  // 0x0048DB50
	explicit SumoFriendList(SumoUser* user) : m_refreshRequested(0), m_pUser(user), m_refreshing(0) {}
	~SumoFriendList();  // 0x0048C320
	int Repopulate();  // 0x0048DB20

	unsigned int m_refreshRequested; // +0x0
	SumoUser* m_pUser; // +0x4
	SlMutex m_updateLock; // +0x8
	SlMutex m_lock; // +0x24
	std::vector<void*> m_friends; // +0x40
	SumoFriend* m_pRecords; // +0x50
	unsigned int m_refreshing; // +0x54
};

int SumoFriend_AllocateArray(SumoFriend** records);  // 0x0048E120
