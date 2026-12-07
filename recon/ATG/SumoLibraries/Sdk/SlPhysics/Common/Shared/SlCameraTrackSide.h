#pragma once
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentShakeInstance.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

namespace SlSimdMath { class SlVector4; }

// No vtable of its own (abstract);
// its virtual function count is unknown.
class SlCameraTrackSide : public ::SlCameraBase
{
public:
    virtual void OnUpdate(float);
    virtual int OnFindNewPosition(SlSimdMath::SlVector4 &, SlSimdMath::SlVector4 &, float) { return 0; }
    virtual int OnGetIsCameraValid() { return 1; }
    virtual int OnDistanceToFar(float) { return 1; }
    virtual float OnGetShakeIntensity() { return 0.0f; }
    void UpdateMatrix();
    void UpdateShake(float);
    void UpdateInfo();
    void FindNewPosition(float);
    int GetCanSeeTarget();

    SlCameraTrackSide();  // 0x004C0880
    // UpdateMatrix();  // 0x004C0BF0
    // UpdateShake(float);  // 0x004C0CD0
    // UpdateInfo();  // 0x004C0FB0
    // FindNewPosition(float);  // 0x004C10C0
    // GetCanSeeTarget();  // 0x004C1200
    bool IsHoldingShot() const;  // 0x007643F0

    float m_hold; // +0x80
    float m_timeOnShot; // +0x84
    float m_distance; // +0x88
    int m_hasShot; // +0x8C
    int m_canSee; // +0x90
    SlSimdMath::SlVector4 m_lastPosition; // +0xA0
    SlSimdMath::SlVector4 m_up; // +0xB0
    SlSimdMath::SlMatrix4 m_matrix; // +0xC0
    float m_shakeIntensity; // +0x100
    int m_shot; // +0x104
    SlCameraTrackSideDef m_def; // +0x110
    SlCameraComponentShakeInstance m_shakeInstance; // +0x200
};
