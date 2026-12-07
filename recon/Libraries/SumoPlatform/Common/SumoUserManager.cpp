// The user manager keeps an array of user pointers and its size.
#include "SumoUser.h"
#include "SumoUserManager.h"
#include "SumoUser_Platform.h"
#include "SumoPlatform.inl"
#include "Libraries/Race/Source/SumoUserEvent.h"
#include "SumoUserInfoCache.h"

SumoUser* SumoUserManager::GetUser(unsigned int index)
{
	if (index >= m_count || m_pUsers == 0)
	{
		return 0;
	}
	return m_pUsers[index];
}

void SumoUserManager::SetMasterUser(SumoUser* user)
{
	SumoUser** const users = m_pUsers;
	const unsigned int count = m_count;
	SumoUser* master = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (users[i]->m_pImpl->m_isMaster)
		{
			master = m_pUsers[i];
			break;
		}
	}
	master->m_pImpl->m_isMaster = 0;
	user->m_pImpl->m_isMaster = 1;
}

SumoUser* SumoUserManager::GetMasterUser()
{
	const unsigned int count = m_count;
	SumoUser** const users = m_pUsers;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (users[i]->m_pImpl->m_isMaster)
		{
			return users[i];
		}
	}
	return 0;
}

// the callback appended to the list under the lock (the vector's growth 0x0048C090)
void SumoUserManager::AddUserCallbackFunc(UserCallbackFunc callback)
{
	m_lock.Lock();
	m_callbacks.push_back(callback);
	m_lock.Unlock();
}

// each listener told of a user event (in line at both PC sites)
void SumoUserManager::TriggerUserCallbacks(SumoUserEvent* event)
{
	m_lock.Lock();
	for (::std::vector<UserCallbackFunc>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		(*it)(event);
	}
	m_lock.Unlock();
}

template void std::vector<SumoUserManager::UserCallbackFunc>::reserve(unsigned int);

// Each user is brought up to date with the platform; the listeners hear when the sign-in status
// changed and when the user was lost.
void SumoUserManager::Update()
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		SumoUser* const user = m_pUsers[i];
		const int status = user->m_pImpl->m_status;
		user->m_pImpl->PlatformUpdate();
		if (SumoPlatform::GetInstance()->m_initData.m_userInfoEnabled != 0)
		{
			user->m_presence.Update(user);
		}
		if (SumoPlatform::GetInstance()->m_initData.m_friendsEnabled != 0 && user->m_friendList.m_refreshRequested != 0)
		{
			user->m_friendList.Int_Repopulate();
		}
		if (status != user->m_pImpl->m_status)
		{
			user->m_friendList.Repopulate();
			SumoUserEvent event;
			event.m_user = user;
			event.m_kind = 0;
			SumoPlatform::GetInstance()->m_userManager.TriggerUserCallbacks(&event);
		}
		if (user->m_pImpl->m_userChanged)
		{
			SumoUserEvent event;
			event.m_user = user;
			event.m_kind = 1;
			SumoPlatform::GetInstance()->m_userManager.TriggerUserCallbacks(&event);
			user->ClearAchievements();
			user->m_pImpl->m_userChanged = 0;
		}
		user->m_dlc.Update(user);
	}
}

// One user per slot; the first starts as the master user.
void SumoUserManager::Init()
{
	m_pUsers = new SumoUser * [m_count];
	for (unsigned int i = 0; i < m_count; ++i)
	{
		m_pUsers[i] = new SumoUser(i);
	}
	if (m_pUsers[0] != 0)
	{
		m_pUsers[0]->m_pImpl->m_isMaster = 1;
	}
}

// a user callback taken out of the list under the lock, the last one moved into its place
void SumoUserManager::RemoveUserCallbackFunc(UserCallbackFunc callback)
{
	m_lock.Lock();
	for (::std::vector<UserCallbackFunc>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		if (*it == callback)
		{
			*it = m_callbacks.back();
			m_callbacks.pop_back();
			break;
		}
	}
	m_lock.Unlock();
}
