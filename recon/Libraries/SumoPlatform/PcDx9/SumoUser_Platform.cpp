// The platform record of a user: the Steam persona and the Windows account name once Steam answers.
// The master user follows Steam's logged on state; everyone else copies the master user. On Steam
// every other privilege is simply allowed.
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include "steam_api.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include <windows.h>

void SumoUser_Platform::PlatformUpdate()
{
	if (SteamUser() == 0 || SteamClient() == 0)
	{
		SlDebugPrintfNoLevel("NO STEAM");
	}
	if (m_isMaster)
	{
		if (SteamUser() != 0 && SteamUser()->BLoggedOn())
		{
			m_isOnline = 1;
			m_isAllowedOnlinePlay = 1;
			m_status = SumoUser::kStatus_Online;
		}
		else
		{
			m_isOnline = 0;
			m_status = SumoUser::kStatus_Local;
			m_isAllowedOnlinePlay = 0;
		}
	}
	else
	{
		SumoUser* const master = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
		if (master != 0)
		{
			m_status = master->GetStatus();
			m_isOnline = master->IsOnline();
			m_isAllowedOnlinePlay = master->IsAllowedOnlinePlay();
			if (master->m_pImpl != 0)
			{
				master->GetPlatformName(m_platformName);
				if (master->m_pImpl != 0)
				{
					m_language = master->m_pImpl->m_language;
					if (master->m_pImpl != 0)
					{
						m_locale = master->m_pImpl->m_locale;
					}
				}
			}
		}
	}
	m_isAllowedToViewOthersProfiles = 1;
	m_isAllowedToViewFriendsProfiles = 1;
	m_isAllowedCommunicationWithFriends = 1;
	m_isAllowedToPurchaseContent = 1;
	m_isAllowedToBroadcastPresence = 1;
	m_isAllowedToBroadcastPresenceToFriends = 1;
}

SumoUser_Platform::SumoUser_Platform(int index)
	: m_guest(0), m_userChanged(0), m_isOnline(0), m_pad(index), m_status(5), m_isMaster(0),
	m_platformName("NOT_SET"), m_onlineName("NOT_SET")
{
	m_isAllowedCommunication = 1;
	if (SteamFriends() != 0 && SteamFriends()->GetPersonaName() != 0)
	{
		m_platformName = SlStringT<char>(SteamFriends()->GetPersonaName());
		char accountName[264];
		DWORD size = 257;
		GetUserNameA(accountName, &size);
		m_onlineName = SlStringT<char>(accountName);
	}
}
