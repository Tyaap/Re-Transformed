#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "vector"
#include "SumoFriendRecord.h"

class SumoFriendRecord;

class SumoUser;

class SumoFriendList
{
public:
    int Int_Repopulate();
    explicit SumoFriendList(SumoUser *user) : m_refreshRequested(0), m_pUser(user), m_refreshing(0) {}
    ~SumoFriendList();  // 0x0048C320
    int Repopulate();  // 0x0048DB20
    // Int_Repopulate();  // 0x0048DB50

    unsigned int m_refreshRequested; // +0x0
    SumoUser * m_pUser; // +0x4
    SlMutex m_updateLock; // +0x8
    SlMutex m_lock; // +0x24
    ::std::vector<void *> m_friends; // +0x40
    SumoFriendRecord * m_pRecords; // +0x50
    unsigned int m_refreshing; // +0x54
};

int SumoFriendRecord_AllocateArray(SumoFriendRecord** records);  // 0x0048E120
