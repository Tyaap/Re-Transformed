// The platform layer is a singleton made on first use (0x32C bytes from the global allocator).
#include <windows.h>
#include "SumoPlatform.inl"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "AchievementSystemPlatform.h"
#include "SumoPlatform.h"
#include "steam_api.h"
#include "SumoUser.h"
#include "SumoUser_Platform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformSupport.h"

// the platform thread: its running flag, the semaphore it signals on leaving, and the thread
int SumoPlatform::m_bIsRunning;   // 0x00E9A96C
int g_SumoPlatform_threadSuspended;   // 0x00E9A970
SlSemaphoreSlow SumoPlatform::ms_EndThreadSemaphore;   // 0x00EC1B94 the platform thread waits on it for work
int g_bExitGameRequestReceived;                                            // 0x00BC3E24 (set while the game quits)
SlThread_Platform SumoPlatform::ms_UpdateThread;   // 0x00BC1C04 runs SumoPlatform_ThreadMain (statically initialised)

SumoPlatform::SumoPlatform()
	: m_unknown2E0(0)
	, m_pPlatform(0)
	, m_language(0)
	, m_localeRegion(0)
	, m_localeCountry(0)
{
	m_achievements.m_pPlatform = 0;
	g_SumoPlatform_Instance = this;
}

// the platform thread stopped, then the achievements and the platform data destroyed
void SumoPlatform::Shutdown()
{
	m_bIsRunning = 0;
	ms_EndThreadSemaphore.Wait();
	ms_UpdateThread.Wait(-1);
	if (m_achievements.m_pPlatform != 0)
	{
		m_achievements.m_pPlatform->FreeData();
		delete m_achievements.m_pPlatform;
	}
	delete m_pPlatform;
	m_pPlatform = 0;
}

// The platform's Steam state, then Steam itself when the settings ask for it, and what Steam says
// of the locale. 1 with Steam, 3 without it.
int SumoPlatform::PreInit(SumoPlatformPreInitData& data)
{
	SumoPlatform_Platform* const platform = new SumoPlatform_Platform;
	m_pPlatform = platform;
	if (platform == 0)
	{
		return 3;
	}
	m_preInitData = data;
	int result = 3;
	if (data.m_useSteam == true)    // cmp byte, 1: compared with true, not tested
	{
		const bool initialised = SteamAPI_Init();
		platform->m_steamInitialised = initialised;
		if (initialised)
		{
			result = 1;
			SumoPlatform_GetLocaleRegion(&m_localeRegion);
			SumoPlatform_GetSteamLanguage(&m_language);
			SumoPlatform_GetLocaleCountry(&m_localeCountry);
		}
	}
	return result;
}

// The platform thread: stores the stats when asked, updates the users, and hands a user the
// achievement list once the stats have arrived. Once a second, until SumoPlatform::Shutdown.
unsigned int SumoPlatform_ThreadMain(void* data)
{
	SumoPlatform* const platform = static_cast<SumoPlatform*>(data);
	SumoPlatform::m_bIsRunning = 1;
	do
	{
		if (g_SumoPlatform_threadSuspended != 0)
		{
			break;
		}
		AchievementSystem_Platform* const stats = platform->m_achievements.m_pPlatform;
		if (stats != 0 && stats->m_storeStats != 0)
		{
			if (SteamUserStats() != 0 && SteamUserStats()->StoreStats())
			{
				stats->m_storeStats = 0;
			}
			if (g_SumoPlatform_threadSuspended != 0)
			{
				continue;
			}
		}
		platform->m_userManager.Update();
		if (g_SumoPlatform_threadSuspended == 0)
		{
			const int count = static_cast<int>(platform->m_userManager.m_count);
			for (int i = 0; i < count; ++i)
			{
				SumoUser* const user = platform->m_userManager.GetUser(i);
				if (user->m_achievementCount == 0 && platform->m_achievements.IsStatsRequested() != 0
					&& user->m_pImpl != 0 && user->m_pImpl->m_status != SumoUser::kStatus_NotSignedIn && user->m_pImpl->m_status != SumoUser::kStatus_ConnectionLost)
				{
					const AchievementSystem_Platform* const ready = platform->m_achievements.m_pPlatform;
					if (ready != 0 && ready->m_statsRequested != 0 && ready->m_statsReady != 0 && ready->m_ppAchievements != 0)
					{
						user->m_ppAchievements = ready->m_ppAchievements;
						user->m_achievementCount = ready->m_achievementCount;
					}
				}
			}
			Sleep(1000);
		}
	} while (SumoPlatform::m_bIsRunning != 0);
	SumoPlatform::ms_EndThreadSemaphore.Signal();
	return 0;
}

int SumoPlatform::Init(SumoPlatformInitData& data)
{
	SumoPlatform_Platform* const platformData = m_pPlatform;
	m_initData = data;
	int result = 2;
	if (platformData != 0)
	{
		platformData->m_online = platformData->m_steamInitialised;
		result = platformData->m_online != 0 ? 1 : 3;
	}
	m_userManager.Init();
	if (data.m_achievementsEnabled != 0)
	{
		m_achievements.Create();
	}
	SlThreadCreationParams params;
	params.m_stackSize = 0;
	params.m_priority = -99999;
	params.m_affinity = m_pPlatform->m_threadParam;
	params.m_pEntry = SumoPlatform_ThreadMain;
	params.m_pName = "SumoPlatform";
	params.m_pData = this;
	ms_EndThreadSemaphore.Create(1, 0);
	ms_UpdateThread.m_pEntry = params.m_pEntry;
	ms_UpdateThread.m_pData = params.m_pData;
	ms_UpdateThread.Run(params);
	return result;
}

// the sign-in UI is only a flag of the platform data: set for the online request (bit 0x10
// of the flags), else cleared
int SumoPlatform::ShowSignInUI(unsigned int, unsigned int flags)
{
	if ((flags & 0x10) != 0)
	{
		m_pPlatform->m_signInUI = 1;
		return 0;
	}
	m_pPlatform->m_signInUI = 0;
	return 0;
}
