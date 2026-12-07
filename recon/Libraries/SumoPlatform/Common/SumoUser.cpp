// SumoUser is a 4-byte handle: its only member points at a per-user record owned elsewhere,
// and every accessor returns a default when that pointer is null.
//
// GetOnlineName copies the record's online name unless the output is
// that string itself; it returns 2 without a record, otherwise 0.
//
// Identifiers that are not from the matched symbols
// (m_pImpl, the SumoUser_Platform members and their meanings) are descriptive guesses.
#include "SumoUser.h"
#include "SumoUser_Platform.h"
#include "SumoUserInfoCache.h"
#include <stddef.h>
#include "SumoAchievementData.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SumoPlatform.h"
#include "SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"

int SumoUser::IsOnline()
{
	int result = 0;
	if (m_pImpl != 0)
	{
		result = m_pImpl->m_isOnline;
	}
	return result;
}

int SumoUser::GetStatus()
{
	int result = kStatus_ConnectionLost;
	if (m_pImpl != 0)
	{
		result = m_pImpl->m_status;
	}
	return result;
}

int SumoUser::IsAllowedOnlinePlay()
{
	int result = 0;
	if (m_pImpl != 0)
	{
		result = m_pImpl->m_isAllowedOnlinePlay;
	}
	return result;
}

int SumoUser::GetOnlineName(SlStringT<char>& name)
{
	if (m_pImpl == 0)
	{
		return 2;
	}
	SlStringT<char>& own = m_pImpl->m_onlineName;
	if (&name != &own)
	{
		SlStringT<char>::IntAssign(name, own.m_pData, own.m_uLength);
	}
	return 0;
}

int SumoUser::IsAllowedCommunication()
{
	return m_pImpl != 0 ? m_pImpl->m_isAllowedCommunication : 0;
}

int SumoUser::IsAllowedCommunicationWithFriends()
{
	return m_pImpl != 0 ? m_pImpl->m_isAllowedCommunicationWithFriends : 0;
}

int SumoUser::IsAllowedToViewOthersProfiles()
{
	return m_pImpl != 0 ? m_pImpl->m_isAllowedToViewOthersProfiles : 0;
}

int SumoUser::IsAllowedToViewFriendsProfiles()
{
	return m_pImpl != 0 ? m_pImpl->m_isAllowedToViewFriendsProfiles : 0;
}

void SumoUser::SetAllowedCommunication(int allowed)
{
	m_pImpl->m_isAllowedCommunication = allowed;
}

void SumoUser::ClearAchievements()
{
	if (m_ppAchievements != 0)
	{
		for (unsigned int i = 0; i < m_achievementCount; ++i)
		{
			delete m_ppAchievements[i];
		}
		delete[] m_ppAchievements;
		m_ppAchievements = 0;
		m_achievementCount = 0;
	}
	else
	{
		m_achievementCount = 0;
	}
}

SumoUser::SumoUser(int index)
	: m_pImpl(0), m_achievementCount(0), m_ppAchievements(0), m_friendList(this),
	m_unknown130(0), m_unknown134(this), m_unknown138(0), m_unknown13C(0), m_unknown194(0)
{
	Init(index);
}

int SumoUser::Init(int index)
{
	m_pImpl = new SumoUser_Platform(index);
	if (SumoPlatform::GetInstance()->m_initData.m_friendsEnabled != 0)
	{
		SumoFriendRecord_AllocateArray(&m_friendList.m_pRecords);
		m_friendList.m_friends.reserve(100);
	}
	return 0;
}
