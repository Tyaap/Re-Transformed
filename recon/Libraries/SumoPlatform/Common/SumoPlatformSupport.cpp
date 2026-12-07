// The weapon pods draw numbers from a xorshift generator.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformSupport.h"
#include <windows.h>
#include "SlCore/Common/SlStringT.h"
#include "SumoUser.h"
#include "SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformRegion.h"
#include "AchievementSystem.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "SumoUserManager.h"
#include "SumoUserInfoCache.h"
#include "SumoUser_Platform.h"
#include "AchievementSystemPlatform.h"

#include "steam_api.h"
#include "SlCore/Common/SlDebug.h"

struct GameOverlayActivated_t;
struct UserAchievementStored_t;
struct UserStatsReceived_t;
struct UserStatsStored_t;

namespace
{
	// The countries of the locale names: the country's number, its region and its two letter code.
	struct SumoLocaleCountry
	{
		int m_country;
		int m_region;  // SumoPlatformRegion
		const wchar_t* m_code;
	};

	typedef int (WINAPI* GetUserDefaultLocaleNameFn)(wchar_t*, int);
}

bool SumoUser::IsConnectionLost()
{
	const SumoUser_Platform* const impl = m_pImpl;
	if (impl != 0 && impl->m_status != SumoUser::kStatus_NotSignedIn && impl->m_status != SumoUser::kStatus_ConnectionLost)
	{
		return false;
	}
	return true;
}

// the platform object asked Steam for the user's stats (the system in EAX)
int AchievementSystem::IsStatsRequested()
{
	if (m_pPlatform == 0)
	{
		return 0;
	}
	return m_pPlatform->m_statsRequested;
}

void SumoPlatform::AddEventListener(void (*function)(int, void*, void*), void* user)
{
	SumoPlatformListener listener;
	listener.function = function;
	listener.user = user;
	m_lock.Lock();
	m_eventListeners.push_back(listener);
	m_lock.Unlock();
}

// pairs of words copied into new storage (the destination in EAX)
void SumoFriendList_CopyEntries(unsigned int* destination, const unsigned int* end, const unsigned int* source)
{
	for (; source != end; source += 2)
	{
		if (destination != 0)
		{
			destination[0] = source[0];
			destination[1] = source[1];
		}
		destination += 2;
	}
}

// every user's presence callback (SumoPresence::SetCallbackFunc, inlined), each under its lock
void SumoUserManager::SetPresenceCallbackFunc(SumoPresence::CallbackFunc callback)
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		SumoPresence& presence = m_pUsers[i]->m_presence;
		presence.m_lock.Lock();
		presence.m_callback = callback;
		presence.m_lock.Unlock();
	}
}

// the platform's name for the user: 2 without platform data, 3 while it is not valid, else 0
int SumoUser::GetPlatformName(SlStringT<char>& name)
{
	SumoUser_Platform* const impl = m_pImpl;
	if (impl == 0)
	{
		return 2;
	}
	if (impl->m_isOnline == 0)
	{
		return 3;
	}
	name = impl->m_platformName;
	return 0;
}

int SumoSaveData_GetSize()
{
	return 0x98;
}

// a signed decimal number at the start of the text
int SumoPlatform_ParseInt(const char* text)
{
	bool negative = false;
	if (*text == '-')
	{
		negative = true;
		++text;
	}
	else if (*text == '+')
	{
		++text;
	}
	int value = 0;
	while (*text != '\0' && static_cast<unsigned char>(*text - '0') <= 9)
	{
		value = *text - '0' + value * 10;
		++text;
	}
	return negative ? -value : value;
}

void SumoPlatform_Platform::OnGameOverlayActivated(GameOverlayActivated_t* activated)
{
	m_overlayActive = activated->m_bActive != 0;
}

// (a destructor pointer of the entries' new[]: the entry in ECX)
SumoAchievement::~SumoAchievement()
{
}

// the entries' new[] (the entry in ECX)
SumoAchievement::SumoAchievement() : m_id(0), m_achieved(0), m_name("NOT_SET", 0x80), m_description("NOT_SET", 0x80)
{
}

// (the id in ECX, the flag in EDX, the entry on the stack)
SumoAchievement::SumoAchievement(int id, int achieved, const SlStringT<char>& name, const SlStringT<char>& description)
	: m_id(id), m_achieved(achieved), m_name(name.AsChar(), 0x80), m_description(description.AsChar(), 0x80)
{
}

// the Steam achievements object made and the user's stats asked for
void AchievementSystem::Create()
{
	AchievementSystem_Platform* const platform = new AchievementSystem_Platform();
	m_pPlatform = platform;
	if (platform != 0)
	{
		if (SteamUserStats() != 0)
		{
			SteamUserStats()->RequestCurrentStats();
		}
		platform->m_statsRequested = 1;
	}
}

// (the object in ESI) the callbacks registered and the words cleared
AchievementSystem_Platform::AchievementSystem_Platform()
	: m_statsReceivedCallback(this, &AchievementSystem_Platform::OnUserStatsReceived),
	m_statsStoredCallback(this, &AchievementSystem_Platform::OnUserStatsStored),
	m_achievementStoredCallback(this, &AchievementSystem_Platform::OnAchievementStored),
	m_statsRequested(0), m_statsReady(0), m_storeStats(0), m_achievementCount(0), m_ppAchievements(0), m_pEntries(0)
{
}

AchievementSystem_Platform::~AchievementSystem_Platform()
{
	FreeData();
}

// (the object in ESI)
int AchievementSystem_Platform::FreeData()
{
	if (m_ppAchievements != 0)
	{
		delete[] m_ppAchievements;
		m_ppAchievements = 0;
	}
	if (m_pEntries != 0)
	{
		delete[] m_pEntries;
		m_pEntries = 0;
	}
	return 0;
}

// (the user in ECX, the achievement in EDX, the object on the stack) Steam takes the name, the id in
// decimal; the platform thread stores the stats
void AchievementSystem_Platform::Issue(SumoUser* user, SumoAchievement* achievement)
{
	if (user->m_pImpl->m_isMaster && achievement->m_achieved == 0 && SteamUserStats() != 0)
	{
		SlStringT<char> name;
		name.Sprintf("%d", achievement->m_id);
		SteamUserStats()->SetAchievement(name.AsChar());
		m_storeStats = 1;
	}
}

// this game's stats arrived: an entry made for each of Steam's achievements
void AchievementSystem_Platform::OnUserStatsReceived(UserStatsReceived_t* received)
{
	if (received->m_nGameID == SteamUtils()->GetAppID())
	{
		m_achievementCount = SteamUserStats()->GetNumAchievements();
		m_ppAchievements = new SumoAchievement * [m_achievementCount];
		m_pEntries = new SumoAchievement[m_achievementCount];
		for (unsigned int i = 0; i < m_achievementCount; ++i)
		{
			bool achieved = false;
			SlStringT<char> apiName(SteamUserStats()->GetAchievementName(i));
			if (received->m_eResult == k_EResultOK)
			{
				SteamUserStats()->GetAchievement(apiName.AsChar(), &achieved);
			}
			SlStringT<char> name(SteamUserStats()->GetAchievementDisplayAttribute(apiName.AsChar(), "name"));
			SlStringT<char> description(SteamUserStats()->GetAchievementDisplayAttribute(apiName.AsChar(), "desc"));
			m_ppAchievements[i] = new (&m_pEntries[i]) SumoAchievement(SumoPlatform_ParseInt(apiName.AsChar()), achieved ? 1 : 0, name, description);
		}
		m_statsReady = 1;
	}
}

// this game's stats stored; when some failed to validate Steam has put them back: entries made again
void AchievementSystem_Platform::OnUserStatsStored(UserStatsStored_t* stored)
{
	if (stored->m_nGameID == SteamUtils()->GetAppID())
	{
		const EResult result = stored->m_eResult;
		if (result == k_EResultOK)
		{
			SlDebugPrintfNoLevel("StoreStats - success\n");
			return;
		}
		if (result == k_EResultInvalidParam)
		{
			SlDebugPrintfNoLevel("StoreStats - some failed to validate\n");
			UserStatsReceived_t received;
			received.m_eResult = k_EResultOK;
			received.m_nGameID = SteamUtils()->GetAppID();
			OnUserStatsReceived(&received);
			return;
		}
		SlDebugPrintfNoLevel("StoreStats - failed, %d\n", result);
	}
}

// a stored achievement of this game: unlocked, or its progress
void AchievementSystem_Platform::OnAchievementStored(UserAchievementStored_t* stored)
{
	if (stored->m_nGameID == SteamUtils()->GetAppID())
	{
		if (stored->m_nMaxProgress == 0)
		{
			SlDebugPrintfNoLevel("Achievement '%s' unlocked!", stored->m_rgchAchievementName);
			return;
		}
		SlDebugPrintfNoLevel("Achievement '%s' progress callback, (%d,%d)\n", stored->m_rgchAchievementName, stored->m_nCurProgress, stored->m_nMaxProgress);
	}
}

// the Steam overlay's friends list (2) or its invite dialog (3); the other two arguments are not
// used.
int SumoPlatform::ShowUI(int type, unsigned int, void*)
{
	switch (type)
	{
	case kUI_Friends:
		SteamFriends()->ActivateGameOverlay("Friends");
		break;
	case kUI_Invite:
		SteamFriends()->ActivateGameOverlay("LobbyInvite");
		return 1;
	}
	return 1;
}

// 0x00A61710 the countries the locale names map to
const SumoLocaleCountry g_SumoPlatform_localeCountries[62] =
{
	{ 1, SumoPlatformRegion_Oceania, L"AU" },
	{ 2, SumoPlatformRegion_Europe, L"AT" },
	{ 3, SumoPlatformRegion_Europe, L"BE" },
	{ 4, SumoPlatformRegion_RestOfWorld, L"BR" },
	{ 5, SumoPlatformRegion_NorthAmerica, L"CA" },
	{ 6, SumoPlatformRegion_RestOfWorld, L"CL" },
	{ 7, SumoPlatformRegion_China, L"CN" },
	{ 8, SumoPlatformRegion_RestOfWorld, L"CO" },
	{ 9, SumoPlatformRegion_Europe, L"CZ" },
	{ 10, SumoPlatformRegion_Europe, L"DK" },
	{ 11, SumoPlatformRegion_Europe, L"FI" },
	{ 12, SumoPlatformRegion_Europe, L"FR" },
	{ 13, SumoPlatformRegion_Europe, L"DE" },
	{ 14, SumoPlatformRegion_Europe, L"GR" },
	{ 15, SumoPlatformRegion_Asia, L"HK" },
	{ 16, SumoPlatformRegion_Europe, L"HU" },
	{ 17, SumoPlatformRegion_Asia, L"IN" },
	{ 18, SumoPlatformRegion_Europe, L"IE" },
	{ 19, SumoPlatformRegion_Europe, L"IT" },
	{ 20, SumoPlatformRegion_Japan, L"JP" },
	{ 21, SumoPlatformRegion_Korea, L"KR" },
	{ 21, SumoPlatformRegion_Korea, L"KP" },
	{ 22, SumoPlatformRegion_NorthAmerica, L"MX" },
	{ 23, SumoPlatformRegion_Europe, L"NL" },
	{ 24, SumoPlatformRegion_Oceania, L"NZ" },
	{ 25, SumoPlatformRegion_Europe, L"NO" },
	{ 26, SumoPlatformRegion_Europe, L"PL" },
	{ 27, SumoPlatformRegion_Europe, L"PT" },
	{ 28, SumoPlatformRegion_Asia, L"SG" },
	{ 29, SumoPlatformRegion_Europe, L"SK" },
	{ 30, SumoPlatformRegion_RestOfWorld, L"ZA" },
	{ 31, SumoPlatformRegion_Europe, L"ES" },
	{ 32, SumoPlatformRegion_Europe, L"SE" },
	{ 33, SumoPlatformRegion_Europe, L"CH" },
	{ 34, SumoPlatformRegion_Taiwan, L"TW" },
	{ 35, SumoPlatformRegion_Europe, L"GB" },
	{ 35, SumoPlatformRegion_Europe, L"UK" },
	{ 36, SumoPlatformRegion_NorthAmerica, L"US" },
	{ 37, SumoPlatformRegion_Asia, L"RU" },
	{ 38, SumoPlatformRegion_Asia, L"AE" },
	{ 39, SumoPlatformRegion_RestOfWorld, L"AR" },
	{ 40, SumoPlatformRegion_RestOfWorld, L"BG" },
	{ 41, SumoPlatformRegion_Asia, L"BH" },
	{ 42, SumoPlatformRegion_Europe, L"CY" },
	{ 43, SumoPlatformRegion_Europe, L"HR" },
	{ 44, SumoPlatformRegion_RestOfWorld, L"ID" },
	{ 45, SumoPlatformRegion_Asia, L"IL" },
	{ 46, SumoPlatformRegion_Europe, L"IS" },
	{ 47, SumoPlatformRegion_Asia, L"KW" },
	{ 48, SumoPlatformRegion_Asia, L"LB" },
	{ 49, SumoPlatformRegion_Europe, L"LU" },
	{ 50, SumoPlatformRegion_Europe, L"MT" },
	{ 51, SumoPlatformRegion_Asia, L"MY" },
	{ 52, SumoPlatformRegion_Asia, L"OM" },
	{ 53, SumoPlatformRegion_RestOfWorld, L"PE" },
	{ 54, SumoPlatformRegion_Asia, L"QA" },
	{ 55, SumoPlatformRegion_Europe, L"RO" },
	{ 56, SumoPlatformRegion_Asia, L"SA" },
	{ 57, SumoPlatformRegion_Europe, L"SI" },
	{ 58, SumoPlatformRegion_Asia, L"TH" },
	{ 59, SumoPlatformRegion_Europe, L"TR" },
	{ 60, SumoPlatformRegion_Europe, L"UA" },
};

// The region of the user's locale ("en-GB": what follows the '-'); 0 when it is not known. The
// function exists from Vista on.
int __stdcall SumoPlatform_GetLocaleRegion(int* region)
{
	*region = 0;
	const HMODULE kernel = GetModuleHandleA("kernel32.dll");
	if (kernel != 0)
	{
		const GetUserDefaultLocaleNameFn getName = reinterpret_cast<GetUserDefaultLocaleNameFn>(GetProcAddress(kernel, "GetUserDefaultLocaleName"));
		if (getName != 0)
		{
			wchar_t name[0x55];
			getName(name, 0x55);
			const wchar_t* code = name;
			while (*code++ != L'-')
			{
			}
			if (*code != 0)
			{
				for (unsigned int i = 0; i < 62; ++i)
				{
					if (_wcsicmp(code, g_SumoPlatform_localeCountries[i].m_code) == 0)
					{
						*region = g_SumoPlatform_localeCountries[i].m_region;
						break;
					}
				}
			}
		}
	}
	return 1;
}

// The game's language from Steam's; 0 when it is not one of these. "japanese" is tested twice, so
// that 17 is never set.
int __stdcall SumoPlatform_GetSteamLanguage(int* language)
{
	*language = 0;
	const char* const name = SteamApps()->GetCurrentGameLanguage();
	if (_stricmp(name, "english") == 0)
	{
		*language = 2;
		return 1;
	}
	if (_stricmp(name, "french") == 0)
	{
		*language = 3;
		return 1;
	}
	if (_stricmp(name, "german") == 0)
	{
		*language = 4;
		return 1;
	}
	if (_stricmp(name, "italian") == 0)
	{
		*language = 5;
		return 1;
	}
	if (_stricmp(name, "spanish") == 0)
	{
		*language = 6;
		return 1;
	}
	if (_stricmp(name, "japanese") == 0)
	{
		*language = 7;
		return 1;
	}
	if (_stricmp(name, "korean") == 0)
	{
		*language = 8;
		return 1;
	}
	if (_stricmp(name, "tchinese") == 0)
	{
		*language = 9;
		return 1;
	}
	if (_stricmp(name, "schinese") == 0)
	{
		*language = 10;
		return 1;
	}
	if (_stricmp(name, "portuguese") == 0)
	{
		*language = 11;
		return 1;
	}
	if (_stricmp(name, "polish") == 0)
	{
		*language = 12;
		return 1;
	}
	if (_stricmp(name, "russian") == 0)
	{
		*language = 13;
		return 1;
	}
	if (_stricmp(name, "dutch") == 0)
	{
		*language = 14;
		return 1;
	}
	if (_stricmp(name, "norwegian") == 0)
	{
		*language = 15;
		return 1;
	}
	if (_stricmp(name, "finnish") == 0)
	{
		*language = 16;
		return 1;
	}
	if (_stricmp(name, "japanese") == 0)
	{
		*language = 17;
		return 1;
	}
	if (_stricmp(name, "danish") == 0)
	{
		*language = 18;
	}
	return 1;
}

// The number of the user's locale's country, as SumoPlatform_GetLocaleRegion finds it.
int __stdcall SumoPlatform_GetLocaleCountry(int* country)
{
	*country = 0;
	const HMODULE kernel = GetModuleHandleA("kernel32.dll");
	if (kernel != 0)
	{
		const GetUserDefaultLocaleNameFn getName = reinterpret_cast<GetUserDefaultLocaleNameFn>(GetProcAddress(kernel, "GetUserDefaultLocaleName"));
		if (getName != 0)
		{
			wchar_t name[0x55];
			getName(name, 0x55);
			const wchar_t* code = name;
			while (*code++ != L'-')
			{
			}
			if (*code != 0)
			{
				for (unsigned int i = 0; i < 62; ++i)
				{
					if (_wcsicmp(code, g_SumoPlatform_localeCountries[i].m_code) == 0)
					{
						*country = g_SumoPlatform_localeCountries[i].m_country;
						break;
					}
				}
			}
		}
	}
	return 1;
}
