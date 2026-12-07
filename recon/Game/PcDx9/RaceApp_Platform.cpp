// The PC start-up: the controller setup is loaded (a function-local static object,
// destroyed at exit), the "clearsteamcloud" / "clearachievements" switches empty the Steam cloud
// files (and the second also clears every achievement and stores the stats), and "internalid
// <text>" keeps up to 15 characters of an id.
#include "Game/PcDx9/RaceApp_Platform.h"
#include "Game/Common/RaceApp.h"
#include "SeCore/Common/SeApp.h"
#include "steam_api.h"
#include <string.h>

#include "PcControllerSetup.h"

// (a function-local static; its guard)
char g_RaceApp_InternalId[16];                                               // 0x00E99908

int RaceApp::OpenApplication_Platform()
{
	static PcControllerSetup s_controllerSetup;
	s_controllerSetup.Load();
	g_RaceApp_InternalId[0] = 0;
	if ((SeApp::ms_pSingleton->FindCommandLineArg("clearsteamcloud") != 0 || SeApp::ms_pSingleton->FindCommandLineArg("clearachievements") != 0) &&
		SteamRemoteStorage() != 0)
	{
		const int files = SteamRemoteStorage()->GetFileCount();
		for (unsigned int i = 0; i < static_cast<unsigned int>(files); ++i)
		{
			int32 size;
			const char* const name = SteamRemoteStorage()->GetFileNameAndSize(i, &size);
			SteamRemoteStorage()->FileDelete(name);
		}
	}
	if (SeApp::ms_pSingleton->FindCommandLineArg("clearachievements") != 0 && SteamUserStats() != 0)
	{
		const uint32 achievements = SteamUserStats()->GetNumAchievements();
		for (uint32 i = 0; i < achievements; ++i)
		{
			const char* const name = SteamUserStats()->GetAchievementName(i);
			SteamUserStats()->ClearAchievement(name);
		}
		SteamUserStats()->StoreStats();
	}
	const SeAppCmdLineArg* const internalId = SeApp::ms_pSingleton->FindCommandLineArg("internalid");
	if (internalId != 0 && internalId->GetValueCount() != 0)
	{
		strncpy(g_RaceApp_InternalId, internalId->GetValue(0).AsChar(), 0xF);
	}
	return 1;
}
