#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SumoFriendList.h"
#include "SumoUserInfoCache.h"
#include "Libraries/SumoPlatform/PcDx9/SumoDLCObject_Platform.h"

class SumoAchievement;
class SumoUser_Platform;

class SumoUser
{
public:
    // GetStatus (SumoUser_Platform::m_status). NotSignedIn / Local / Online: the debug render's "NOT_SIGNED_IN" /
    // "LOCAL" / "ONLINE"; Guessed: the other names (SignedIn is counted signed in with Local and Online, Other apart;
    // ConnectionLost: GetStatus without a record, IsConnectionLost).
    enum
    {
        kStatus_NotSignedIn = 0,
        kStatus_SignedIn = 1,
        kStatus_Local = 2,
        kStatus_Online = 3,
        kStatus_Other = 4,
        kStatus_ConnectionLost = 5
    };

    void ClearAchievements();  // 0x0048C600 (this in EDI on the PC)
    bool IsConnectionLost();  // 0x0048B380
    SumoUser(int);  // 0x0048C3D0
    int Init(int);  // 0x0048C510
    // ClearAchievements();  // 0x0048C600
    int GetPlatformName(SlStringT<char>&);  // 0x0048C740
    int GetOnlineName(SlStringT<char>&);  // 0x0048C780
    int IsOnline();  // 0x0048C7B0
    int GetStatus();  // 0x0048C7C0 [callgraph2]
    int IsAllowedOnlinePlay();  // 0x0048C7D0
    int IsAllowedCommunication();  // 0x0048C7E0
    int IsAllowedCommunicationWithFriends();  // 0x0048C7F0
    int IsAllowedToViewOthersProfiles();  // 0x0048C800
    int IsAllowedToViewFriendsProfiles();  // 0x0048C810
    void SetAllowedCommunication(int);  // 0x0048C820

    SumoUser_Platform * m_pImpl; // +0x0
    unsigned int m_achievementCount; // +0x4
    SumoAchievement ** m_ppAchievements; // +0x8
    SumoPresence m_presence; // +0xC
    SumoFriendList m_friendList; // +0xCC
    char m_unknown124[0xC];
    unsigned int m_unknown130; // +0x130
    SumoUser * m_unknown134; // +0x134
    unsigned int m_unknown138; // +0x138
    unsigned int m_unknown13C; // +0x13C
    SumoDLCObject_Platform m_dlc; // +0x140
    unsigned int m_unknown194; // +0x194
};
