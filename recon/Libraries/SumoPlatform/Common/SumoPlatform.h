#pragma once
#include "SumoUserManager.h"
#include "Libraries/Race/Source/SumoPlatformPlatform.h"
#include "AchievementSystem.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "vector"
#include "SumoPlatformTypes.h"
#include "SumoPlatformPreInitData.h"
#include "Libraries/Race/Source/RacingGame/SumoPlatformInitData.h"

class SlSemaphoreSlow;
class SlThread_Platform;

class SumoPlatform
{
public:
    // ShowSignInUI's result (the PC's only returns kSignIn_Ok); PartyManager shows the lost connection
    // dialog for the NoConnection ones, the not-enabled one for NotEnabled. Guessed: the names.
    enum
    {
        kSignIn_Ok = 0,
        kSignIn_NoConnection = 2,
        kSignIn_NoConnection2 = 3,
        kSignIn_NoConnection3 = 5,
        kSignIn_NotEnabled = 6,
        kSignIn_NotEnabled2 = 7
    };

    // ShowUI's type: the overlay page. Guessed: the names (the overlay pages, the callers' names).
    enum
    {
        kUI_Friends = 2,
        kUI_Invite = 3
    };

    void Shutdown();
    void AddEventListener(void (*function)(int, void *, void *), void *user);
    static SlThread_Platform ms_UpdateThread;  // 0x00BC1C04
    static int m_bIsRunning;  // 0x00E9A96C
    static SlSemaphoreSlow ms_EndThreadSemaphore;  // 0x00EC1B94
    static SumoPlatform * GetInstance();  // 0x004173C0
    SumoPlatform();  // 0x0048B3B0
    int PreInit(SumoPlatformPreInitData&);  // 0x0048B440
    int Init(SumoPlatformInitData&);  // 0x0048B500
    // Shutdown();  // 0x0048B610
    int ShowSignInUI(unsigned int, unsigned int);  // 0x0048B830 [callgraph2]
    int ShowUI(int, unsigned int, void*);  // 0x0048B860
    // AddEventListener(void (*)(int, void*, void*), void*);  // 0x0048B8B0

    SlMutex m_lock; // +0x0
    std::vector<SumoPlatformListener> m_eventListeners; // +0x1C
    SumoPlatformPreInitData m_preInitData; // +0x2C
    SumoPlatformInitData m_initData; // +0x54
    int m_unknown2E0; // +0x2E0
    SumoPlatform_Platform * m_pPlatform; // +0x2E4
    int m_language; // +0x2E8
    int m_localeRegion; // +0x2EC
    int m_localeCountry; // +0x2F0
    SumoUserManager m_userManager; // +0x2F4
    AchievementSystem m_achievements; // +0x328
};

extern int g_bExitGameRequestReceived;                                     // 0x00BC3E24 (any update may set it)
