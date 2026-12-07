#pragma once

class AchievementSystem_Platform;
class SumoAchievement;
class SumoUser;

class AchievementSystem
{
public:
    void Create();
    int IsStatsRequested();
    // IsStatsRequested();  // 0x0048B3A0
    // Create();  // 0x0048C8F0
    void Issue(SumoUser*, SumoAchievement*);  // 0x0048CA10

    AchievementSystem_Platform * m_pPlatform; // +0x0
};
