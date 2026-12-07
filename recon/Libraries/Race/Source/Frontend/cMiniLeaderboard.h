#pragma once
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "cMouseMenuHelper.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "MiniLeaderboardCache.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cMiniLeaderboard : public ::cFrontEndScene
{
public:
    virtual ~cMiniLeaderboard(); // 0x008CEE60
    virtual void PreUpdate() override; // 0x008CE6A0
    virtual void Update() override; // 0x008CE900
    virtual void PostUpdate() override; // 0x008CDBA0
    virtual void ClearData() override; // 0x008CDCA0
    virtual void Finish() override; // 0x008CDCD0

    static bool m_bHasTriggeredOff;  // 0x00C5714D
    static bool m_bHide;  // 0x00C5714B
    static bool m_bOn;  // 0x00C5714C
    static bool m_bShow;  // 0x00C5714A
    static bool m_bStartRefresh;  // 0x00C5714E
    static bool m_bTriggeredLeaderboard;  // 0x00C57150
    static bool m_bTriggeredOn;  // 0x00BB3A20
    static int m_iFilter;  // 0x00BB3A24
    static char m_szCallingscreen[50];  // 0x00C57118
    static unsigned int m_uLeaderboardID;  // 0x00C57158
    static unsigned int m_uLeaderboardMode;  // 0x00C57154
    static MiniLeaderboardCache m_Cache[10];  // 0x00C56C90
    static bool m_bReading;  // 0x00C5714F

    static void SetCallingScreen(const char*);  // 0x008CDA80 [scored]
    void Proceed();  // 0x008CDAA0
    static void TriggerOff();  // 0x008CDB90
    void UpdateLeaderboardCacheOnline();  // 0x008CDCE0
    int GetCachedScore(int);  // 0x008CDE50 [callgraph2]
    void OverrideInfo();  // 0x008CDE80
    static int SetLeaderboard(unsigned int, unsigned int, bool);  // 0x008CE560
    // ~cMiniLeaderboard();  // 0x008CE5B0
    cMiniLeaderboard();  // 0x008CEBD0 [scored]

    CSizedStringGen * m_gamertagTexts[2]; // +0x1C
    CSizedStringGen * m_positionTexts[2]; // +0x24
    CSizedStringGen * m_scoreTexts[2]; // +0x2C
    CSizedStringGen * m_timeTexts[2]; // +0x34
    ::cTouchMenuHelper m_touchHelper; // +0x3C
    ::cTouchAreaList m_areas; // +0x50
    ::cMouseMenuHelper m_mouseHelper; // +0x1D54
    SlSingleTouchTracker m_touchTracker; // +0x1D74
    int m_signingIn; // +0x1DAC
};
