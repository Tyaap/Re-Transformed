#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class SlCameraComponentCollisionDef;
class SlCameraComponentCollisionListener;
class SlCameraComponentCommon;
class SlCameraInfo;
class SlPhysicsManager;
struct SlCameraComponentCollisionCallback;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlCameraComponentCollisionInstance : public SlCollisionListener
{
public:
    SlCameraComponentCollisionInstance();
    virtual ~SlCameraComponentCollisionInstance();
    virtual void OnAddPoint(SlCollisionPoint*);
    // SlCameraComponentCollisionInstance();  // 0x004BF6F0
    // ~SlCameraComponentCollisionInstance();  // 0x004BF820
    // ~SlCameraComponentCollisionInstance();  // 0x004BF860
    void SetName(const char*, const char*);  // 0x004BF920
    void AddCollisionToWorld(SlPhysicsManager*, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x004BF9A0 [file-fp]
    void Update(const SlCameraComponentCommon&, SlCameraInfo&, const SlCameraComponentCollisionDef&);  // 0x004BFAA0
    // OnAddPoint(SlCollisionPoint*);  // 0x004BFD10
    void UpdatePhantomOverlap(const SlSimdMath::SlVector4&);  // 0x004BFE40
    void DoRayCast(const SlSimdMath::SlVector4&);  // 0x004BFF90
    void DoMinDistCheckSimple();  // 0x004C0070
    void DoMinDistCheck();  // 0x004C0150
    void DoBlending();  // 0x004C03C0

    unsigned int m_rayCollisionMask; // +0x8
    SlCollisionPhantom m_phantom; // +0x10
    SlCollisionRay m_ray; // +0x170
    SlCollShapeSphere * m_pSphere; // +0x3C0
    unsigned int m_rayCollisionFlags; // +0x3C4
    SlSimdMath::SlVector4 m_overlapOffset; // +0x3D0
    SlSimdMath::SlVector4 m_resolvedPosition; // +0x3E0
    SlSimdMath::SlVector4 m_localPosition; // +0x3F0
    float m_blendTime; // +0x400
    unsigned int m_collided; // +0x404
    SlCameraInfo * m_pInfo; // +0x408
    const SlCameraComponentCommon * m_pCommon; // +0x40C
    const SlCameraComponentCollisionDef * m_pDef; // +0x410
    SlCameraComponentCollisionListener * m_pListener; // +0x414
    SlCameraComponentCollisionCallback * m_pCallback; // +0x418
};
