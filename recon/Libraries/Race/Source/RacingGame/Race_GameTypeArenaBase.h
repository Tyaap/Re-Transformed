#pragma once
#include "Race_GameTypeBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

class Race_GameTypeArenaBase : public Race_GameTypeBase
{
public:
    // Guessed: the names (behaviour). The central text state, in the modes' m_introState: Start and Shown go
    // Idle on the next HUD update; Show (set with the central string) shows the text to every viewport.
    enum
    {
        kIntroState_Start = 0,
        kIntroState_Idle = 1,
        kIntroState_Show = 2,
        kIntroState_Shown = 3
    };

    // Guessed: the names (behaviour). The versus result overlay state, in the modes' m_resultState: Create makes
    // "VERSUS_OVERLAY_SCREENS" and goes Idle; Show (the game is decided) plays the result in, Hold keeps it 3 s,
    // Hide plays it out and goes Idle.
    enum
    {
        kResultState_Create = 0,
        kResultState_Idle = 1,
        kResultState_Show = 2,
        kResultState_Hold = 3,
        kResultState_Hide = 4
    };

    virtual ~Race_GameTypeArenaBase(); // 0x0088E8E0
    virtual int EnableGameNodes(unsigned int) override; // 0x0088E660
    virtual unsigned int Succeeded(int) override; // 0x0076FE10
    virtual int GetJumboMapMode() { return 1; } // 0x0052CCC0

    Race_GameTypeArenaBase();  // 0x0088E630 [vtable-ref]

    int m_nodesOn; // +0x110
    int m_finished; // +0x114
};

class Racer;
namespace SlSimdMath { class SlVector4; }

class ArenaNavObject
{
public:
    ArenaNavObject();
    SlSimdMath::SlVector4 &GetCurrentDest();
    // GetCurrentDest();  // 0x0088E530
    void SetUseLOSTest(unsigned int);  // 0x0088E540
    void CalculateRoute(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0088E920
    void SetTarget(Racer*, SlSimdMath::SlVector4&, float);  // 0x0088E9F0
    // ArenaNavObject();  // 0x0088EAF0
    ~ArenaNavObject();  // 0x0088EB90
    void Update(SlSimdMath::SlVector4&, float);  // 0x0088EC40 [scored]

    Se_TDataArray<unsigned int> m_path; // +0x0
    SlCollisionRay m_ray; // +0x20
    SlSimdMath::SlVector4 m_goal; // +0x270
    SlSimdMath::SlVector4 m_next; // +0x280
    SlSimdMath::SlVector4 m_lastSeen; // +0x290
    unsigned int m_index; // +0x2A0
    Racer * m_pTarget; // +0x2A4
    float m_speed; // +0x2A8
    float m_speedCurrent; // +0x2AC
    int m_hasRoute; // +0x2B0
    int m_hasTarget; // +0x2B4
    unsigned int m_useLOSTest; // +0x2B8
    unsigned int m_lOSTimer; // +0x2BC
    int m_goalSeen; // +0x2C0
};
