#pragma once
#include "SlCore/Common/SlStringT.h"

class SumoUser_Platform
{
public:
    void PlatformUpdate();
    SumoUser_Platform(int);  // 0x0048DC00
    // PlatformUpdate();  // 0x0048DE30

    unsigned int m_guest : 1; unsigned int m_userChanged : 1; // +0x0
    int m_isOnline; // +0x4
    unsigned int m_pad; // +0x8
    int m_status; // +0xC
    unsigned int m_isMaster : 1; // +0x10
    SlStringT<char> m_platformName; // +0x14
    SlStringT<char> m_onlineName; // +0x34
    int m_language; // +0x54
    int m_locale; // +0x58
    int m_isAllowedOnlinePlay; // +0x5C
    int m_isAllowedCommunication; // +0x60
    int m_isAllowedCommunicationWithFriends; // +0x64
    int m_isAllowedToViewOthersProfiles; // +0x68
    int m_isAllowedToViewFriendsProfiles; // +0x6C
    int m_unknown70; // +0x70
    int m_unknown74; // +0x74
    int m_unknown78; // +0x78
};
