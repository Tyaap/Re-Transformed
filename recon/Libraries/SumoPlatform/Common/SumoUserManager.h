#pragma once
#include "SlCore/Common/SlMutex.h"
#include "SumoUserInfoCache.h"
#include <vector>

struct SumoUserCallbackData;

class SumoUserManager
{
public:
	typedef void (*UserCallbackFunc)(SumoUserCallbackData*);
	void AddUserCallbackFunc(UserCallbackFunc callback);  // 0x0048BF60
	void RemoveUserCallbackFunc(UserCallbackFunc callback);  // 0x0048BFF0
	void TriggerUserCallbacks(SumoUserCallbackData* event);
	void Update();  // 0x0048BC60
	void SetPresenceCallbackFunc(SumoPresence::CallbackFunc callback);  // 0x0048C050
	SumoUserManager() : m_pUsers(0), m_count(4) {}
	void Init();  // 0x0048BB60
	SumoUser* GetUser(unsigned int index);  // 0x0048BC40
	SumoUser* GetMasterUser();  // 0x0048BEE0
	void SetMasterUser(SumoUser* user);  // 0x0048BF10

	SumoUser** m_pUsers; // +0x0
	unsigned int m_count; // +0x4
	SlMutex m_lock; // +0x8
	std::vector<UserCallbackFunc> m_callbacks; // +0x24
};
