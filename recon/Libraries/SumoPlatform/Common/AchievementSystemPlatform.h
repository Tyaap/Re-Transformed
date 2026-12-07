#pragma once
// AchievementSystem_Platform (hand-written; the generator includes it for the class): the
// achievement system on Steam's user stats, 0x54 bytes, made by AchievementSystem::Create. The class
// name is from its callbacks; the member names are descriptive.
#include "SumoAchievementData.h"
#include "steam_api.h"

class SumoUser;
struct UserAchievementStored_t;
struct UserStatsReceived_t;
struct UserStatsStored_t;

class AchievementSystem_Platform
{
public:
	AchievementSystem_Platform();                       // 0x0048C830
	~AchievementSystem_Platform();                      // 0x0048C960 (deleting form)

	// the entries' arrays freed
	int FreeData();                                     // 0x0048CBF0
	// the achievement set with Steam for a user with the flag, unless it is already held
	void Issue(SumoUser* user, SumoAchievement* achievement);   // 0x0048CC70

	void OnUserStatsReceived(UserStatsReceived_t* received);        // 0x0048CD60
	void OnUserStatsStored(UserStatsStored_t* stored);              // 0x0048D060
	void OnAchievementStored(UserAchievementStored_t* stored);      // 0x0048D160

	CCallback<AchievementSystem_Platform, UserStatsReceived_t, false> m_statsReceivedCallback;      // +0x00
	CCallback<AchievementSystem_Platform, UserStatsStored_t, false> m_statsStoredCallback;          // +0x14
	CCallback<AchievementSystem_Platform, UserAchievementStored_t, false> m_achievementStoredCallback;  // +0x28
	int m_statsRequested;                               // +0x3C: RequestCurrentStats was called
	int m_statsReady;                                   // +0x40: the entries are made
	int m_storeStats;                                   // +0x44: the platform thread is to store the stats
	unsigned int m_achievementCount;                    // +0x48
	SumoAchievement** m_ppAchievements;               // +0x4C: a pointer to each entry
	SumoAchievement* m_pEntries;                      // +0x50
};
