#pragma once
#include "SeCore/Common/SeClockManagerTypes.h"
#include "list"
#include "Libraries/Race/Source/cMovingAvg.h"
#include "SlInput/Common/SlSingleTouchTracker.h"

class cGestureBase
{
public:
    virtual ~cGestureBase() {} // 0x006A18B0
    virtual void Update(); // 0x0075C390

    void AddMovement(float, float);
    cGestureBase() : m_avgX(4), m_avgY(4), m_pTouchPad(0) {}

    ::cMovingAvg m_avgX; // +0x4
    ::cMovingAvg m_avgY; // +0x98
    float m_lastX; // +0x12C
    float m_lastY; // +0x130
    float m_totalDX; // +0x134
    float m_totalDY; // +0x138
    SlSingleTouchTracker m_tracker; // +0x13C
    SlTouchPad * m_pTouchPad; // +0x174
};

#include "SeCore/Common/SePtr.h"
class cSwipeFilter : public ::cGestureBase
{
public:
    virtual void Update() override; // 0x0075C470

    // A swipe filter: the gesture base (inlined: its two four-sample moving averages, its touch
    // tracker, no touch pad), a swipe of at least 150 at a starting speed of 20, none detected yet.
    cSwipeFilter()  // 0x006A1830
    {
        m_minDistance = 150.0f;
        m_swipeDetected = 0;
        m_startSpeed = 20.0f;
        m_swiping = 0;
    }
    void GetSwipe(float*, float*, float*) const;  // 0x0075C330

    unsigned int m_swipeDetected; // +0x178
    int m_swiping; // +0x17C
    float m_swipeDistance; // +0x180
    float m_startX; // +0x184
    float m_startY; // +0x188
    char m_unknown18C[0x8];
    float m_speed; // +0x194
    float m_minDistance; // +0x198
    float m_startSpeed; // +0x19C
};

#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeInstanceSceneNode;
class SeMenu;
class SeWindowNode;
class SlGamepad;
class SumoToolRenderNode;

class SecondaryScreenManager : public SeManagerBase
{
public:
    // Guessed: the names. What the screen shows, in m_mode (Race_GameTypeBase: ReadyToStart sets Race, Stop and
    // the dtor FrontEnd).
    enum
    {
        kMode_FrontEnd = 0,
        kMode_Race = 1
    };

    // Guessed: the names. OnUpdate's state, in m_request: Check looks for the screen, Load waits on its
    // resource, Loaded sets it up; the last three run UpdateCommon (SetMode, SetPaused).
    enum
    {
        kRequest_Check = 0,
        kRequest_Load = 1,
        kRequest_Loaded = 2,
        kRequest_FrontEnd = 3,
        kRequest_Race = 4,
        kRequest_RacePaused = 5
    };

    // Nested type written by hand (Libraries/Race/Source/SecondaryScreenManager_TouchCallback.inl):
    // pad screen's touch objects report to (JumboMapHUD, ShinobiUI, PursuitWeaponUI derive from it):
    // every registered object whose SumoTool object contains a touch hears of it.
    class TouchCallback
    {
    public:
    	virtual ~TouchCallback() {}                                              // slot 0, 0x00403440 (inline: inlined into the derived destructors)
    	virtual void OnTouch(unsigned int object, float x, float y, int event) = 0;  // slot 1 (event 0 down, 1 off)
    };

    // An element of the touch object list (a std::list; the original's SecondaryScreenManager::sTouchRegister):
    // a SumoTool object hash and the callback told of touches inside it.
    // Member names are descriptive.
    class sTouchRegister
    {
    public:
    	unsigned int m_object;                              // +0x00 the SumoTool object hash
    	TouchCallback* m_pCallback;                         // +0x04
    };

    virtual ~SecondaryScreenManager(); // 0x006A2F10
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x0068A050
    virtual int OnCreateObjects() override; // 0x00665DB0
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x006A33B0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006A29E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006A29E0
    virtual SeManagerBase * GetManager() const override; // 0x006A29F0
    virtual int GetManagerListVisible() override; // 0x006A2A10
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006A2A20
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006A2A30
    virtual int OnOpen() override; // 0x006A1810
    virtual void OnPostManagersInitialised() override; // 0x006A34B0
    virtual void OnDeleteObjects() override; // 0x006A1800
    virtual void OnClose() override; // 0x00519B60

    void RemoveTouchObjects(unsigned int);
    static SecondaryScreenManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A40C
    static SE_RTTI m_SE_RTTI;  // 0x00EAA038

    SePtr<SeWindowNode > GetWindow();  // 0x00668390
    void AddToScene(SePtr<SeInstanceNode >);  // 0x006683C0
    void SetPaused(unsigned int);  // 0x006A1640
    void StartSumoToolScene(unsigned int, unsigned int, unsigned int);  // 0x006A16A0
    void StopSumoToolScene(unsigned int);  // 0x006A1720
    void ShowSumoToolScene(unsigned int, unsigned int);  // 0x006A1780
    int GetAllowedToUse();  // 0x006A17D0 [scored]
    void SetCloneRenderList(unsigned int, unsigned int);  // 0x006A1950
    void SetMode(int);  // 0x006A1990
    void SetSwipeScene(int);  // 0x006A19C0
    void ShowSwipeScene(unsigned int, float, float);  // 0x006A1B10
    void CloneP(unsigned int);  // 0x006A1CA0
    void OnFlipDisplay();  // 0x006A1D10
    void SetActAsPrimaryDisplay(unsigned int);  // 0x006A1F00
    void SetClone(unsigned int);  // 0x006A1F70 [callgraph3]
    void TouchDown(float, float);  // 0x006A2030 [file-fp]
    void TouchOff(float, float);  // 0x006A21E0
    // RemoveTouchObjects(unsigned int);  // 0x006A22F0
    void CheckTouch();  // 0x006A2360
    SecondaryScreenManager();  // 0x006A2850
    // ~SecondaryScreenManager();  // 0x006A2A40
    void AddTouchObject(unsigned int, SecondaryScreenManager::TouchCallback*);  // 0x006A2B30
    void UpdateCommon();  // 0x006A2B90 [const]
    void CheckForSecondaryScreen();  // 0x006A2F50

    SePtr<SeWindowNode > m_window; // +0xD0
    SePtr<SeInstanceSceneNode > m_pScene; // +0xD8
    SePtr<SumoToolRenderNode > m_pCloneNode; // +0xE0
    SlGamepad * m_pGamepad; // +0xE8
    unsigned int m_pad; // +0xEC
    unsigned int m_clone; // +0xF0
    unsigned int m_cloneRenderList; // +0xF4
    unsigned int m_dialogOpen; // +0xF8
    int m_wasSolo; // +0xFC
    unsigned int m_actAsPrimary; // +0x100
    int m_returnToFrontEnd; // +0x104
    unsigned int m_paused; // +0x108
    char m_unknown10C[0x4];
    unsigned int m_touching; // +0x110
    int m_pauseScene; // +0x114
    int m_pauseFrame; // +0x118
    float m_pauseTime; // +0x11C
    float m_downX; // +0x120
    float m_downY; // +0x124
    float m_latestX; // +0x128
    float m_latestY; // +0x12C
    ::cSwipeFilter m_swipeFilter; // +0x130
    float m_time; // +0x2D0
    SePerformanceTimer m_touchTimer; // +0x2D8
    int m_mode; // +0x2F8
    int m_request; // +0x2FC
    SlSingleTouchTracker m_tracker; // +0x300
    ::std::list<sTouchRegister> m_touchObjects; // +0x338
    unsigned int m_swipeScene; // +0x344
    unsigned int m_swipeObject; // +0x348
    char m_unknown34C[0x4]; // up to the class size 0x350
};

extern unsigned int g_SecondaryScreen_Viewport;                             // 0x00BC8F30

class SlTouchPad;
