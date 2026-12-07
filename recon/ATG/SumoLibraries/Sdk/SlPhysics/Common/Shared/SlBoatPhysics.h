#pragma once
#include "SlPhysics/Common/Boat/BoatBuoyancySetup.h"
#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "SlPhysics/Common/Shared/SlBarrelRoll.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Boat/SlBoatControls.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Shared/SlBulletCollision.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"

class BoatBuoyancy;
class BoatDrift;
class BoatNitro;
class BoatPhysicsParts;
class BoatSetup;
class SlBodyTimeStep;
class SlowDown;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class BoatPhysics : public SlBody
{
public:
    void UpdateForwardPreserve();
    void ApplyForwardPreserve();
    void UpdateVelocityOnWater();
    void SetDriveLineToMatchSpeed();  // 0x0075B850 (folded empty body; called by VehicleModel::SetLinVelocity)
    void UpdateSlipAngle();  // 0x004AE1E0
    void UpdateControls(float dt);
    void UpdateUpsideDownRoll(float dt);
    void UpdateWaterFrame();  // 0x004AD940 (this arrives in ESI)
    void UpdateWaterPropertiesForLowLod();
    void OnCreate();
    BoatPhysics();  // 0x004ACE50
    ~BoatPhysics();  // 0x004AD000
    // ~BoatPhysics();  // 0x004AD040
    void Reset();  // 0x004AD140
    void UserCollisionDetect();  // 0x004AD290
    void OnContact(const SlCollisionPoint&);  // 0x004AD2B0
    // UpdateWaterPropertiesForLowLod();  // 0x004AD2E0
    void ApplyAllExternalForces(const SlBodyTimeStep&);  // 0x004AD430
    // UpdateWaterFrame();  // 0x004AD940
    void UpdatePosition(float);  // 0x004ADC90
    void UpdateVelocity(float);  // 0x004ADCC0
    // UpdateControls(float);  // 0x004ADD50
    // UpdateForwardPreserve();  // 0x004ADF70
    // ApplyForwardPreserve();  // 0x004AE050
    // UpdateVelocityOnWater();  // 0x004AE160
    // UpdateSlipAngle();  // 0x004AE1E0
    // UpdateUpsideDownRoll(float);  // 0x004AE390
    // OnCreate();  // 0x004AE6B0
    void SetupCollisionBox(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x004AE760 [scored]
    void UpdateSetup();  // 0x004AE8E0
    void InitFromPhysicsBody(SlBody*);  // 0x004AEA10 [file-fp]
    void ValidateResetPosition(unsigned int, unsigned int);  // 0x004AEA40
    void SetTopSpeedMul(float);  // 0x004AEBD0
    void StartStunt(int, float, float);  // 0x004AEC80
    void UpdateExtraRoll(float);  // 0x004AECE0
    void OnAddToWorld();  // 0x004AEEB0
    void OnRemoveFromWorld();  // 0x004AEED0
    void UpdateSAPVisibility(unsigned int);  // 0x004AEEF0
    void SetLowLod(unsigned int);  // 0x004AEF20 [callgraph2]

    BoatPhysicsParts * m_pParts; // +0x2F0
    BoatSetup * m_pSetup; // +0x2F4
    BoatControls * m_pControls; // +0x2F8
    BoatBuoyancy * m_pBuoyancy; // +0x2FC
    BoatNitro * m_pNitro; // +0x300
    SlowDown * m_pSlowDown; // +0x304
    BoatDrift * m_pDrift; // +0x308
    BoatOutboardMotor * m_pMotor; // +0x30C
    BoatInAir * m_pInAir; // +0x310
    BoatPhysicsWaterTest m_waterTest; // +0x314
    SlCollShapeGroup * m_pShapeGroup; // +0x324
    SlSimdMath::SlVector4 m_gravityForce; // +0x330
    WaterSurfaceProperties m_waterSurface; // +0x340
    SlSimdMath::SlVector4 m_waterForward; // +0x3F0
    SlSimdMath::SlVector4 m_waterSide; // +0x400
    SlSimdMath::SlVector4 m_velocityOnWater; // +0x410
    SlSimdMath::SlVector4 m_waterSamplePoints[6]; // +0x420
    SlSimdMath::SlSimdFloat m_waterTestRadii[6]; // +0x480
    WaterSurfaceProperties * m_pWaterSurfaces[6]; // +0x4E0
    unsigned int m_lowLod; // +0x4F8
    unsigned int m_upsideDown; // +0x4FC
    SlSimdMath::SlMatrix4 m_boxTransform; // +0x500
    char m_unknown540[0x40];
    float m_speed; // +0x580
    float m_slipAngle; // +0x584
    float m_previousSlipAngle; // +0x588
    float m_waterRoll; // +0x58C
    float m_forwardPreserve; // +0x590
    SlBarrelRoll m_barrelRoll; // +0x5A0
    float m_extraRoll; // +0x710
    float m_extraRollVelocity; // +0x714
    SlBulletCollision m_bulletCollision; // +0x720
    unsigned int m_brakeThisFrame; // +0x9A0
    ::ePlatformControlType m_controlType; // +0x9A4
};
