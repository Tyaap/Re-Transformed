#pragma once
#include "SlBarrelRoll.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlBulletCollision.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Car/WheelSurface.h"
#include "ePlatformControlType.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"

class CarAerodynamics;
class CarArcadeDrift;
class CarControls;
class CarDamage;
class CarDriveLine;
class CarInAir;
class CarNitro;
class CarPhysicsParts;
class CarPowerslide;
class CarRollingRoad;
class CarSetup;
class CarSuspension;
class CarTyreModel;
class CarWeightTransfer;
class CarWheel;
class SlBodyTimeStep;
class SlowDown;
namespace SlSimdMath { class SlVector4; }

// A car's wheel (the Wii U symbols name the type: SetDetachWheel__9CarDamageF9eCarWheel..., CalcWeight__17CarWeightTransfer
// F9eCarWheel...); indexes CarPhysics::m_pWheels. Guessed: the enumerator names (1 and 3 are the -x side: CarDamage::SetDetachWheel).
enum eCarWheel
{
    eCarWheel_FrontLeft = 0,
    eCarWheel_FrontRight = 1,
    eCarWheel_RearLeft = 2,
    eCarWheel_RearRight = 3
};

// Base class given by hand (docs/Overrides.csv).
class CarPhysics : public SlBody
{
public:
    void SetSurfaceFunctions(WheelSurfaceFunction surface);
    void SetSurfaceFunctions(void (*surface)(const void *input, void *result));
    void SetLinearVelocityChange(const SlSimdMath::SlVector4 &);
    void SetAngularVelocityChange(const SlSimdMath::SlVector4 &);
    // SetLinearVelocityChange(const SlSimdMath::SlVector4&);  // 0x004A5EB0
    // SetAngularVelocityChange(const SlSimdMath::SlVector4&);  // 0x004A5F80
    CarPhysics();  // 0x004AFA90
    ~CarPhysics();  // 0x004AFDD0
    // ~CarPhysics();  // 0x004AFE10
    void RayCalcWheelAndSuspension(float);  // 0x004AFF80
    void CalculateOnEdgeOfTrack();  // 0x004B09E0
    void ApplySurfaceForces();  // 0x004B0DE0
    void ApplyAllExternalForces(const SlBodyTimeStep&);  // 0x004B12D0
    void ApplyControls(float);  // 0x004B1740
    void PostPhysics(float);  // 0x004B1B70
    void UpdatePosition(float);  // 0x004B1BA0
    void UpdateVelocity(float);  // 0x004B1BD0
    void UpdateWheelVelocityWithDrag(float);  // 0x004B1E00
    void UpdateRollStabiliser();  // 0x004B1F30
    void OnAddToWorld();  // 0x004B2290
    void OnRemoveFromWorld();  // 0x004B22D0
    void UpdateSAPVisibility(unsigned int);  // 0x004B2310
    // SetSurfaceFunctions(void (const WheelSurfaceInput&, WheelSurfaceResult&)*);  // 0x004B2390
    void OnCreate();  // 0x004B23C0
    void SetupCollisionBox(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x004B25D0
    void UpdateSetup(unsigned int);  // 0x004B27F0
    void CalculateRestHeight();  // 0x004B2B30
    float GetSpeedMaxMps() const;  // 0x004B2C80
    int RayCastInternal(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, unsigned int);  // 0x004B2CE0
    void ValidateResetPosition(unsigned int, unsigned int);  // 0x004B2EF0
    void SetSpeedMph(float);  // 0x004B32C0
    void SetTopSpeedMul(float);  // 0x004B3360
    void SetDriveLineToMatchSpeed();  // 0x004B3380
    void Reset();  // 0x004B3540
    void InitFromPhysicsBody(SlBody*);  // 0x004B3880 [file-fp]
    void UserCollisionDetect();  // 0x004B3920
    void UpdateSelfRightCar();  // 0x004B39A0
    void UpdateAutoHandbrake();  // 0x004B3BB0
    int UpdateAutoVelocityHold();  // 0x004B3C40
    void UpdateLowLOD();  // 0x004B3E60
    void PostApplyForces();  // 0x004B4990
    int GetCarPracticallyStill(unsigned int) const;  // 0x004B4DD0
    void TriggerBarrelRoll(int, float, float);  // 0x004B4E90
    void SetControlLowLODAuto(unsigned int);  // 0x004B4EF0 [callgraph3]

    CarPhysicsParts * m_pParts; // +0x2F0
    CarWheel * m_pWheels[4]; // +0x2F4
    CarSuspension * m_pSuspensions[4]; // +0x304
    CarDriveLine * m_pDriveLine; // +0x314
    CarTyreModel * m_pTyreModels[2]; // +0x318
    CarSetup * m_pSetup; // +0x320
    CarControls * m_pControls; // +0x324
    CarAerodynamics * m_pAerodynamics; // +0x328
    CarPowerslide * m_pPowerslide; // +0x32C
    CarWeightTransfer * m_pWeightTransfer; // +0x330
    CarDamage * m_pDamage; // +0x334
    CarRollingRoad * m_pRollingRoad; // +0x338
    SlowDown * m_pSlowDown; // +0x33C
    CarNitro * m_pNitro; // +0x340
    CarArcadeDrift * m_pArcadeDrift; // +0x344
    CarInAir * m_pInAir; // +0x348
    SlSimdMath::SlMatrix4 m_boxTransform; // +0x350
    SlCollShapeGroup * m_pShapeGroup; // +0x390
    float m_restHeight; // +0x394
    unsigned int m_mode; // +0x398
    SlSimdMath::SlVector4 m_appliedGravity; // +0x3A0
    SlSimdMath::SlVector4 m_gravity; // +0x3B0
    SlSimdMath::SlVector4 m_groundVelocity; // +0x3C0
    SlSimdMath::SlVector4 m_groundAngularVelocity; // +0x3D0
    SlSimdMath::SlVector4 m_velocityChange; // +0x3E0
    SlSimdMath::SlVector4 m_angularVelocityChange; // +0x3F0
    int m_onEdgeOfTrack; // +0x400
    float m_wheelHeights[4]; // +0x404
    float m_velocityChangeLength; // +0x414
    float m_speed; // +0x418
    unsigned int m_driveState; // +0x41C
    float m_averageWheelRadius; // +0x420
    float m_airTime; // +0x424
    SlSimdMath::SlVector4 m_trackUp; // +0x430
    unsigned int m_groundMaterial; // +0x440
    unsigned int m_lastGroundMaterial; // +0x444
    int m_axis; // +0x448
    float m_sideSpeed; // +0x44C
    float m_slipAngle; // +0x450
    float m_rollAngle; // +0x454
    float m_previousSlipAngle; // +0x458
    int m_rollStabilising; // +0x45C
    int m_performingStunt; // +0x460
    int m_onRollingRoad; // +0x464
    int m_unknown468; // +0x468
    SlCollisionRay m_ray; // +0x470
    SlCollisionRayGroup m_rayGroup; // +0x6C0
    SlCollisionRayCastResult m_rayResults[20]; // +0x890
    SlBarrelRoll m_barrelRoll; // +0x1290
    SlBulletCollision m_bulletCollision; // +0x1400
    ::ePlatformControlType m_controlType; // +0x1680
};
