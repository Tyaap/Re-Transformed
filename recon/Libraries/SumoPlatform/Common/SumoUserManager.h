#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include <vector>
#include "SumoUserInfoCache.h"

struct SumoUserEvent;

class SumoUserManager
{
public:
    typedef void (*UserCallbackFunc)(SumoUserEvent *);
    void AddUserCallbackFunc(UserCallbackFunc callback);
    void RemoveUserCallbackFunc(UserCallbackFunc callback);
    void TriggerUserCallbacks(SumoUserEvent* event);
    void Update();
    void SetPresenceCallbackFunc(SumoPresence::CallbackFunc callback);
    SumoUserManager() : m_pUsers(0), m_count(4) {}
    void Init();  // 0x0048BB60
    SumoUser * GetUser(unsigned int);  // 0x0048BC40
    // Update();  // 0x0048BC60
    SumoUser * GetMasterUser();  // 0x0048BEE0
    void SetMasterUser(SumoUser*);  // 0x0048BF10
    // AddUserCallbackFunc(void (SumoUserCallbackData*)*);  // 0x0048BF60
    // RemoveUserCallbackFunc(SumoUserManager::UserCallbackFunc);  // 0x0048BFF0
    // SetPresenceCallbackFunc(SumoPresenceData (*)(SumoUser*));  // 0x0048C050

    SumoUser ** m_pUsers; // +0x0
    unsigned int m_count; // +0x4
    SlMutex m_lock; // +0x8
    ::std::vector<UserCallbackFunc> m_callbacks; // +0x24
};
