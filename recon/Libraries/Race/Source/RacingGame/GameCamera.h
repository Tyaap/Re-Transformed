#pragma once
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "SeCore/Common/SePtr.h"

class SeInstanceCameraNode;

class CameraBase
{
public:
    virtual ~CameraBase() { m_pCameraNode = 0; } // 0x0079DC00
    virtual void Update(float) = 0;

    CameraBase();  // inline (Libraries/Race/Source/RacingGame/CameraBase.inl): every game camera's constructor builds it

    // ~CameraBase();  // 0x007649D0

    SePtr<SeInstanceCameraNode > m_pCameraNode; // +0x4
};

#include "SlPhysics/Common/Shared/SlCameraComponentCollision.h"

class Racer;
class SlCameraBase;
class SlCameraSubject;
namespace SlSimdMath { class SlVector4; }

// base SlCameraComponentCollisionCallback at +0xC
class GameCamera : public CameraBase, public SlCameraComponentCollisionCallback
{
public:
    virtual ~GameCamera(); // 0x00766340
    virtual void Update(float) override; // 0x007653B0
    virtual bool IsGameCamera() const { return true; } // 0x005FE060

    void SwitchTo(int cameraType);
    void BlendTo(int cameraType, float time);
    virtual void OnAddPoint(SlCollisionPoint *);  // 0x007646C0 (the collision callback slot 1, this at +0xC)
    virtual bool OnRayHit(const SlCollisionRayCastResult &);  // 0x00764710 (the collision callback slot 2, this at +0xC)
    void UpdateBlendingIn(float dt);
    virtual void OnCustomCollision(SlCameraInfo *, SlCameraComponentCollisionInstance *);  // 0x00764750 (the collision callback slot 3, this at +0xC)

    void Reset();  // 0x00764420
    // UpdateBlendingIn(float);  // 0x007644B0
    void AddToWorld();  // 0x00764690 [file-fp]
    // SwitchTo(GameCamera::eCameraType);  // 0x00764840
    // BlendTo(GameCamera::eCameraType, float);  // 0x007649A0
    GameCamera(Racer*);  // 0x00764A40
    // ~GameCamera();  // 0x00765210

    Racer * m_pRacer; // +0x10
    SlCameraSubject * m_pSubjectCar; // +0x14
    SlCameraSubject * m_pSubjectAir; // +0x18
    SlCameraSubject * m_pSubjectBoat; // +0x1C
    SlCameraSubject * m_pSubjectPreview; // +0x20
    SlCameraComponentCollisionInstance m_collision; // +0x30
    ::SlCameraBase * m_pCameras[13]; // +0x450
    unsigned int m_type; // +0x484
    unsigned int m_previousType; // +0x488
    SlSimdMath::SlVector4 m_subjectPosition; // +0x490
    SlCameraInfo * m_pInfo; // +0x4A0
    SlCameraSubject * m_pSettleSubject; // +0x4A4
    float m_blendTime; // +0x4A8
    float m_blendLength; // +0x4AC
    SlCameraInfo m_blendedInfo; // +0x4B0
    SlCameraInfo m_previousInfo; // +0x4F0
    int m_settleFrames; // +0x530
    float m_settleDirX; // +0x534  Guessed: the name.
    float m_settleDirZ; // +0x538  Guessed: the name.
    float m_delay; // +0x53C
    unsigned int m_armed; // +0x540
};
