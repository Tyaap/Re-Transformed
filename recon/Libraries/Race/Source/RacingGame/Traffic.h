#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SeAudio_Wwise_Event_InstanceNode;
class SeInstanceNode;
class SeInstanceSplineNode;
class TriggerPhantomInstanceNode;

class Traffic
{
public:
    // the kinds (m_kind); Guessed: the names, from the behaviour and the engine events
    enum Kind
    {
        kKind_Plain,
        kKind_Weaver,
        kKind_Blocker,
        kKind_Unused3,
        kKind_JSRBus,
        kKind_JSRSuv,
        kKind_JSRCar,
        kKind_Bus,
        kKind_Car,
        kKind_Suv,
        kKind_Taxi
    };

    void Destroy();  // 0x0075B850 (folded empty body; called by TrafficManagerInstanceNode::OnDelete)
    void PlayEngineAudio(unsigned int);  // 0x0073BBA0
    float GetTrackDistEX(float);  // 0x0073BCF0 [callgraph3]
    void Explode(unsigned int);  // 0x0073BD70 [callgraph2]
    Traffic();  // 0x0073BEC0 [scored]
    ~Traffic();  // 0x0073C000
    void SpawnSpline(int, float, float, float, SeInstanceSplineNode*, int);  // 0x0073C0E0
    void SetActive(unsigned int);  // 0x0073C740
    void UpdatePhantom(float);  // 0x0073C7C0
    void Traffic:: Init(unsigned int, unsigned int);  // 0x0073CC00 [scored]
    void UpdateSpline(float, unsigned int);  // 0x0073CE80 [callers2]
    void ResetVisibility();  // 0x0073D160
    void Spawn(int, float, float, float, Traffic*, float, int);  // 0x0073D270
    void Update(float);  // 0x0073D810

    SePtr<TriggerPhantomInstanceNode > m_node; // +0x0
    SePtr<SeInstanceNode > m_model; // +0x8
    SeAudio_Wwise_Event_InstanceNode * m_pEngine; // +0x10
    NavRacingLineTracker m_tracker; // +0x20
    SlCollisionRay m_ray; // +0x1F0
    SlSimdMath::SlMatrix4 m_frame; // +0x440
    float m_height; // +0x480
    int m_active; // +0x484
    int m_lap; // +0x488
    unsigned int m_passedMask; // +0x48C
    unsigned int m_flaggedMask; // +0x490
    float m_speed; // +0x494
    float m_sway; // +0x498
    int m_kind; // +0x49C
    float m_rate; // +0x4A0
    Traffic * m_pLinked; // +0x4A4
    int m_wave; // +0x4A8
    int m_link; // +0x4AC
    int m_extra; // +0x4B0
    int m_justSpawned; // +0x4B4
    float m_explodeTimer; // +0x4B8
    float m_hornDelay; // +0x4BC
    unsigned int m_enginePlaying; // +0x4C0
    SeInstanceSplineNode * m_pSpline; // +0x4C4
    float m_scaleShown; // +0x4C8
    float m_scale; // +0x4CC
};
