#pragma once
// SumoAchievement (hand-written; the generator includes it for the class): one Steam achievement,
// 0x48 bytes. AchievementSystem_Platform owns the array and hands
// a user the pointers to its elements (SumoUser::m_ppAchievements). The id is the decimal number
// in the Steam API name of the achievement. Member names are descriptive.
#include "SlCore/Common/SlStringT.h"

class SumoAchievement
{
public:
	SumoAchievement();                                  // 0x0048CB50
	SumoAchievement(int id, int achieved, const SlStringT<char>& name, const SlStringT<char>& description);   // 0x0048CAA0
	~SumoAchievement();                                 // 0x0048C6E0

	int m_id;                                           // +0x00
	int m_achieved;                                     // +0x04: the user has it
	SlStringT<char> m_name;                           // +0x08: display name
	SlStringT<char> m_description;                    // +0x28
};
