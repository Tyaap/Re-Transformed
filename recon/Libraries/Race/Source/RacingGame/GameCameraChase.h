#pragma once
#include "Libraries/Race/Source/RacingGame/GameCameraComponentElevation.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"

class SlXMLAttribute;

class GameCameraChaseDef
{
public:
    GameCameraChaseDef();  // 0x006D6620
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007FFC70

    float m_mFYawLookSteerScale; // +0x0
    float m_unknown4; // +0x4
    float m_driftYScale; // +0x8
    float m_driftXTargetOffset; // +0xC
    float m_driftXPositionOffset; // +0x10
    float m_driftCameraBlendTime; // +0x14
    float m_unknown18; // +0x18
    float m_driftLevelCameraShake[4]; // +0x1C
    char m_unknown2C[0xC];
    float m_mFWeaponChaseOffset; // +0x38
    float m_mFWeaponChaseOffsetTime; // +0x3C
    RuCameraComponentElevationDef m_elevationDef; // +0x40
    SlCameraComponentImpactDef m_weaponImpactDef; // +0x68
    SlCameraComponentImpactDef m_eventImpactDef; // +0xB0
};

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

#include "SlPhysics/Common/Shared/SlCameraComponentAccel.h"
#include "SlPhysics/Common/Camera/SlCameraChase.h"

class Racer;

class GameCameraChase : public SlCameraChase
{
public:
    virtual ~GameCameraChase(); // 0x007FFF80
    virtual void OnUpdate(float); // 0x00800030

    GameCameraChase(const char*, Racer*, int);  // 0x007FFE80 [scored]

    GameCameraChaseDef m_chaseDef; // +0x6E0
    Racer * m_pRacer; // +0x7D8
    RuCameraComponentElevationInstance m_elevation; // +0x7DC
    char m_unknown960[0x80];
    float m_yawLook; // +0x9E0
    int m_lastHitState; // +0x9E4
    float m_extraDistance; // +0x9E8
    unsigned int m_transitionState; // +0x9EC
    SlCameraSpring m_tiltRollSpring; // +0x9F0
    SlCollisionRay m_ray; // +0xA10
    int m_cameraIndex; // +0xC60
    unsigned int m_blendFrames; // +0xC64
    unsigned int m_blendFlags; // +0xC68
    float m_driftBlend; // +0xC6C
};
