#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplaneUserCollisionListener.h"

class HoverPlaneParams;
class Racer;
class SlAeroplane;
namespace SlSimdMath { class SlVector4; }

class RacerCollisionResponsePlaneHover : public SlCollisionListener
{
public:
    virtual ~RacerCollisionResponsePlaneHover(); // 0x007C3230

    void Reset();  // 0x007C23C0
    void InitialiseForUse(const SlSimdMath::SlVector4&);  // 0x007C2460
    // ~RacerCollisionResponsePlaneHover();  // 0x007C24D0
    float GetHeightAboveTrack(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x007C2560 [scored]
    void UpdateTargetHeight();  // 0x007C2630
    void UpdateRoll(float, unsigned int);  // 0x007C2930
    void UpdateElevation(float, Racer*, float);  // 0x007C2C90
    void ApplyForces(float);  // 0x007C2E40
    RacerCollisionResponsePlaneHover();  // 0x007C3120
    unsigned int FindCurrentSurface(float, Racer*);  // 0x007C3270
    void Update(float, SlAeroplane*, float);  // 0x007C3DF0 [scored]

    HoverPlaneParams * m_pParams; // +0x8
    SlCollisionObject * m_pGround; // +0xC
    SlCollisionRay m_ray; // +0x10
    WaterSurfaceProperties m_water; // +0x260
    SlAeroplane * m_pBody; // +0x310
    SlSimdMath::SlVector4 m_lastSide; // +0x320
    SlSimdMath::SlVector4 m_up; // +0x330
    SlSimdMath::SlVector4 m_defaultUp; // +0x340
    SlSimdMath::SlVector4 m_smoothedUp; // +0x350
    SlSimdMath::SlVector4 m_surfacePoint; // +0x360
    SlSimdMath::SlVector4 m_lastUp; // +0x370
    int m_mode; // +0x380
    float m_height; // +0x384
    float m_targetHeight; // +0x388
    float m_elevationSpeed; // +0x38C
    float m_timeSinceProbe; // +0x390
    float m_probe; // +0x394
    int m_rayHit; // +0x398
    int m_hasLastSide; // +0x39C
    float m_timeOffTrack; // +0x3A0
    NavRacingLineTracker m_tracker; // +0x3B0
};

extern HoverPlaneParams g_HoverPlaneParams;                               // 0x00B95CA0 (RacerCollisionResponsePlaneHover.cpp)

class RacerPlaneUserCollision : public SlAeroplaneUserCollisionListener
{
public:
    virtual void OnUserCollision(SlAeroplane*) override; // 0x007C39F0

    RacerPlaneUserCollision(Racer*);  // 0x007C24B0 [vtable-ref]

    Racer * m_pRacer; // +0x4
};
