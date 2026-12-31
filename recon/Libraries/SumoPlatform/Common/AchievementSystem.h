#pragma once

class AchievementSystem_Platform;
class SumoAchievement;
class SumoUser;

class AchievementSystem
{
public:
	void Init();  // 0x0048C8F0
	int IsStatsRequested();  // 0x0048B3A0
	void Issue(SumoUser* user, SumoAchievement* achievement);  // 0x0048CA10

	AchievementSystem_Platform* m_pPlatform; // +0x0
};
