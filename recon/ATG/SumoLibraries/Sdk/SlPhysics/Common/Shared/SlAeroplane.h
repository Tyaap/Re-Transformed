#pragma once
#include "SlBarrelRoll.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneDrift.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"

class PlaneControls
{
public:
    void Update(float, ::ePlatformControlType);
    PlaneControls() { Reset(); }
    void Reset() { m_stickSensitivityX = 0; m_stickSensitivityY = 0; m_rawStick = 0; m_throttleAxis = 0.0f; m_steerMode = 0; m_roll = 0.0f; m_pitch = 0.0f; m_throttle = 0.0f; m_brakeScale = 0.0f; m_brakeAxis = 0.0f; m_brakeScaleAxis = 0.0f; m_boostAxis = 0.0f; m_elevatorAxis = 0.0f; m_rudderAxis = 0.0f; m_brake = 0.0f; m_boostActive = 0.0f; m_unknown28 = 0.0f; m_unknown30 = 0.0f; m_drift = 0.0f; m_throttleAssist = 1.0f; }
    void SetPitch(float);  // 0x004A96C0
    float GetThrottle() const;  // 0x004A9700
    // Update(float, ePlatformControlType);  // 0x004CE570
    void SetThrottle(float);  // 0x006B1E30
    void SetRoll(float);  // 0x006B1E70
    void SetBrake(float);  // 0x006B1EB0
    void SetDrift(float);  // 0x006B1EF0
    void SetBoost(float);  // 0x007BF9D0
    void SetThrottleAxis(float);  // 0x007C5FA0
    void SetSteerAxis(float);  // 0x007C5FE0
    void SetBrakeAxis(float);  // 0x007C6020

    const SlAeroplaneControlSetup * m_pSetup; // +0x0
    float m_roll; // +0x4
    float m_pitch; // +0x8
    float m_throttle; // +0xC
    float m_brake; // +0x10
    float m_boostActive; // +0x14
    float m_stickSensitivityX; // +0x18
    float m_stickSensitivityY; // +0x1C
    float m_brakeScale; // +0x20
    float m_elevatorAxis; // +0x24
    float m_unknown28; // +0x28
    float m_rudderAxis; // +0x2C
    float m_unknown30; // +0x30
    float m_throttleAxis; // +0x34
    float m_brakeAxis; // +0x38
    float m_brakeScaleAxis; // +0x3C
    float m_boostAxis; // +0x40
    float m_drift; // +0x44
    float m_throttleAssist; // +0x48
    unsigned int m_steerMode; // +0x4C
    unsigned int m_rawStick; // +0x50
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlBulletCollision.h"
#include "SlPhysics/Common/Car/SlCarNitro.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ePlatformControlType.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"

class SlAeroplaneUpAxisListener;
class SlAeroplaneUserCollisionListener;
class SlBodyTimeStep;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlAeroplane : public SlBody
{
public:
    SlSimdMath::SlVector4 UpdateYaw(float);
    void UpdateTrackAngles();
    void ApplyThrust();
    SlSimdMath::SlVector4 UpdateRoll(float);
    void UpdateSpeedFraction();
    void SetupCollisionShape();
    void ApplyGravity();
    ~SlAeroplane();
    SlAeroplane();  // 0x004A9730
    // ~SlAeroplane();  // 0x004A9960
    // ~SlAeroplane();  // 0x004A99D0
    void OnCreate();  // 0x004A9B10
    void Reset();  // 0x004A9B30
    void InitFromPhysicsBody(SlBody*);  // 0x004A9CF0 [file-fp]
    void UpdateSetup();  // 0x004A9D20
    // SetupCollisionShape();  // 0x004A9E50
    void ApplyAllExternalForces(const SlBodyTimeStep&);  // 0x004AA020 [callers2]
    // UpdateTrackAngles();  // 0x004AA610
    void UpdateTrackUp(float);  // 0x004AA800
    // ApplyThrust();  // 0x004AAD70
    // ApplyGravity();  // 0x004AAFA0
    // UpdateYaw(float);  // 0x004AB450
    // UpdateRoll(float);  // 0x004AB4F0
    void ApplyDrag();  // 0x004AB710
    void StartStunt(int, float, float);  // 0x004ABB00
    // UpdateSpeedFraction();  // 0x004ABBF0
    void UpdateVelocity(float);  // 0x004ABCB0
    void UpdatePosition(float);  // 0x004ABD90
    void UserCollisionDetect();  // 0x004ABEB0
    void OnAddToWorld();  // 0x004AC330
    void OnRemoveFromWorld();  // 0x004AC360
    void UpdateSAPVisibility(unsigned int);  // 0x004AC390
    void UpdateWaterPushAway();  // 0x004AC3D0
    void SetTopSpeedMul(float);  // 0x004AC860

    SlAeroplaneSetup m_setup; // +0x2F0
    PlaneControls m_controls; // +0x4E0
    SlAeroplaneDrift m_drift; // +0x534
    SlowDown m_slowDown; // +0x5D0
    SlSimdMath::SlVector4 m_bodyCorners[3]; // +0x5F0
    float m_speed; // +0x620
    float m_multiplier; // +0x624
    float m_trackPitch; // +0x628
    float m_trackRoll; // +0x62C
    float m_speedFraction; // +0x630
    SlBarrelRoll m_barrelRoll; // +0x640
    float m_climbLimit; // +0x7B0
    SlAeroplaneUserCollisionListener * m_pUserCollisionListener; // +0x7B4
    SlAeroplaneUpAxisListener * m_pUpAxisListener; // +0x7B8
    SlSimdMath::SlMatrix4 m_trackFrame; // +0x7C0
    SlSimdMath::SlVector4 m_yawAxis; // +0x800
    SlSimdMath::SlVector4 m_sideAxis; // +0x810
    SlSimdMath::SlVector4 m_rollAxis; // +0x820
    SlSimdMath::SlVector4 m_trackUp; // +0x830
    SlSimdMath::SlVector4 m_worldUp; // +0x840
    SlSimdMath::SlVector4 m_climbPush; // +0x850
    float m_unknown860; // +0x860
    SlCollisionRay m_ray; // +0x870
    float m_thrustSpeedScale; // +0xAC0
    float m_rudder; // +0xAC4
    float m_elevator; // +0xAC8
    float m_stickX; // +0xACC
    float m_stickY; // +0xAD0
    SlCollShapeGroup * m_pShapeGroup; // +0xAD4
    SlSimdMath::SlMatrix4 m_shapeTransforms[2]; // +0xAE0
    SlBulletCollision m_bulletCollision; // +0xB60
    ::ePlatformControlType m_controlType; // +0xDE0
};
