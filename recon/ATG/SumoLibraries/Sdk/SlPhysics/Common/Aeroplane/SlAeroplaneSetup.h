#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlXMLAttribute;
namespace SlSimdMath { class SlVector4; }

class SlAeroplaneGeneralSetup
{
public:
    SlAeroplaneGeneralSetup();  // 0x004B8A50
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004B8AF0

    SlSimdMath::SlVector4 m_centerOfMass; // +0x0
    SlSimdMath::SlVector4 m_inertia; // +0x10
    float m_mass; // +0x20
    SlSimdMath::SlVector4 m_collisionBodyMin; // +0x30
    SlSimdMath::SlVector4 m_collisionBodyMax; // +0x40
    SlSimdMath::SlVector4 m_collisionWingMin; // +0x50
    SlSimdMath::SlVector4 m_collisionWingMax; // +0x60
    int m_collisionFilter70; // +0x70
    int m_collisionFilter74; // +0x74
    int m_collisionFilter78; // +0x78
    float m_restitution; // +0x7C
    float m_friction; // +0x80
    float m_waterCollisionDistance; // +0x84
    float m_waterPokeAmount; // +0x88
    float m_waterPokeRadius; // +0x8C
    int m_collisionFilter90; // +0x90
    int m_collisionFilter94; // +0x94
};

#include "SlPhysics/Common/SlCoreDataCurve.h"

class SlAeroplaneMainSetup
{
public:
    SlAeroplaneMainSetup();  // 0x004B8480
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004B8620
    // operator=(const SlAeroplaneMainSetup&);  // 0x006B2B90  RETURNS AN OBJECT BY VALUE (hidden pointer); type not known

    float m_pitchRate; // +0x0
    float m_rollRate; // +0x4
    float m_yawRate; // +0x8
    float m_rollLimitDegs; // +0xC
    float m_pitchLimitDegs; // +0x10
    float m_autoPitchElevatorMul; // +0x14
    float m_maxSpeed; // +0x18
    float m_maxSpeedDownHill; // +0x1C
    float m_minSpeed; // +0x20
    float m_gravityMul; // +0x24
    float m_upDeadzoneDegs; // +0x28
    float m_downDeadzoneDegs; // +0x2C
    SlCoreDataCurve m_maxSpeedTurnMod; // +0x30
    float m_angularDrag; // +0x58
    float m_accelerationRate; // +0x5C
    float m_dragLateral; // +0x60
    float m_turnSlowdownForce; // +0x64
    float m_thrust; // +0x68
    float m_boostMultiplier; // +0x6C
    float m_barrelRollStrafeDist; // +0x70
    float m_barrelRollStrafeDistUp; // +0x74
    float m_airBrake; // +0x78
    float m_barrelRollTime; // +0x7C
};

class SlAeroplaneControlSetup
{
public:
    SlAeroplaneControlSetup();  // 0x004B7F90
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004B8000

    float m_rudderSpeed; // +0x0
    float m_rudderRestoreSpeed; // +0x4
    float m_elevatorSpeed; // +0x8
    float m_elevatorRestoreSpeed; // +0xC
    float m_brakeSpeed; // +0x10
    float m_nitroSpeedIn; // +0x14
    float m_nitroSpeedRestore; // +0x18
    float m_octagonCircleScale; // +0x1C
    float m_rudderControlPowers[7]; // +0x20
    float m_elevatorControlPowers[7]; // +0x3C
    float m_tiltRudderPower; // +0x58
    float m_tiltElevatorPower; // +0x5C
};

#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

class SlAeroplaneDriftSetup
{
public:
    SlAeroplaneDriftSetup();  // 0x004B8D70
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004B8E40

    unsigned int m_allow; // +0x0
    float m_enterTime; // +0x4
    float m_exitTime; // +0x8
    float m_enterTurnRatePower; // +0xC
    float m_rollAngleDegs; // +0x10
    float m_rollRateMul; // +0x14
    float m_pitchRateMul; // +0x18
    float m_maxRudder; // +0x1C
    float m_noThrottleExtraRudder; // +0x20
    float m_minRudder; // +0x24
    float m_rudderPower; // +0x28
    float m_fTiltAngleMinDegs; // +0x2C
    float m_fTiltAngleMaxDegs; // +0x30
    float m_fTiltSpring; // +0x34
    float m_fTiltDamping; // +0x38
    SlArcadeDriftStickRateSetup m_stickRate; // +0x3C
    SlArcadeDriftExtraRateSetup m_extraRate; // +0x50
};

struct WaterSurfaceProperties;
namespace SlSimdMath { class SlSimdFloat; }

class SlAeroplaneSetup
{
public:
    typedef void (*GetWaterPropertiesBatchFn)(const SlSimdMath::SlVector4 *, const SlSimdMath::SlSimdFloat *, WaterSurfaceProperties **, unsigned int);
    SlAeroplaneSetup();  // 0x004B7F00
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004B7F40

    SlAeroplaneGeneralSetup m_general; // +0x0
    SlAeroplaneMainSetup m_main; // +0xA0
    SlAeroplaneControlSetup m_control; // +0x120
    SlAeroplaneDriftSetup m_drift; // +0x180
    GetWaterPropertiesBatchFn m_pGetWaterPropertiesBatch; // +0x1E0
};
