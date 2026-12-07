// AchievementSystem.cpp: split from SumoPlatformSupport.cpp (the Wii U object AchievementSystem holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "SumoUser.h"
#include "SumoPlatform.h"
#include "AchievementSystem.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "SumoUserManager.h"
#include "SumoUserInfoCache.h"
#include "AchievementSystemPlatform.h"
#include "steam_api.h"
#include "SlCore/Common/SlDebug.h"

void AchievementSystem::Issue(SumoUser* user, SumoAchievement* achievement)
{
	AchievementSystem_Platform* const platform = m_pPlatform;
	if (platform != 0)
	{
		platform->Issue(user, achievement);
	}
}
