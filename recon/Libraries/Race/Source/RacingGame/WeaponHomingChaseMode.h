#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
class SlXMLAttribute;

class WeaponSetupChaseMode
{
public:
    WeaponSetupChaseMode();  // 0x007E5350
    // WeaponSetupChaseMode();  // 0x007E5350
    void Serialise(char*, SlXMLAttribute*, unsigned int);  // 0x008ACF30

    float m_targetSpeedMod; // +0x0
    float m_maxSpeedMph; // +0x4
    float m_minSpeedMph; // +0x8
    float m_accn; // +0xC
    float m_dccn; // +0x10
    float m_yawTurnMinSpeed; // +0x14
    float m_yawTurnMaxSpeed; // +0x18
    float m_turnModTime; // +0x1C
    float m_turnDccnMaxDist; // +0x20
    float m_turnDccn; // +0x24
    float m_turnDccnAngle; // +0x28
    float m_turnDccnMaxTime; // +0x2C
    float m_maxTimeOutOfFOV; // +0x30
    float m_halfAngle; // +0x34
    float m_targetFOVMaxDistance; // +0x38
    float m_activationRange; // +0x3C
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class Racer;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponHomingChaseMode
{
public:
    void ResetFOVTest();  // no PC copy (inlined)
    SlSimdMath::SlVector4 CalcTurnBraking(float);  // 0x008AD3D0
    int IsPointInFOV(const SlSimdMath::SlVector4&);  // 0x008AD4C0
    void UpdateSteering(float);  // 0x008AD620
    void UpdateVelocity(float);  // 0x008AD700
    int IsInFOV(Racer*);  // 0x008ADA10
    void CalculateFOVPlanes();  // 0x008ADAD0
    void SetTarget(Racer*);  // 0x008ADC90
    void ForceActiveTarget(Racer*);  // 0x008ADCD0
    void Reset();  // 0x008ADD20
    void ForceTargetLost(Racer*);  // 0x008ADE00
    int TargetStillValid(float);  // 0x008ADE40
    WeaponHomingChaseMode();  // 0x008ADEB0
    void UpdateActiveState(float, unsigned int&);  // 0x008ADED0
    void UpdateActivation(float, unsigned int&);  // 0x008ADF40
    unsigned int Update(float, const SlSimdMath::SlVector4&, float, const SlSimdMath::SlMatrix4&, unsigned int&);  // 0x008ADFD0

    WeaponObject * m_pWeapon; // +0x0
    SlSimdMath::SlVector4 m_velocity; // +0x10
    int m_active; // +0x20
    WeaponSetupChaseMode m_setup; // +0x24
    Racer * m_pTarget; // +0x64
    Racer * m_pLastTarget; // +0x68
    SlSimdMath::SlVector4 m_targetStep; // +0x70
    float m_yawTurnSpeed; // +0x80
    float m_activeTime; // +0x84
    float m_steering; // +0x88
    int m_turnBraking; // +0x8C
    int m_steeringSettled; // +0x90
    Racer * m_pLostTarget; // +0x94
    float m_timeOutOfFOV; // +0x98
    char m_unknown9C[0x4];
    SlSimdMath::SlSimdFloat m_targetDistance; // +0xA0
    SlSimdMath::SlMatrix4 m_matrix; // +0xB0
    SlSimdMath::SlVector4 m_planes[4]; // +0xF0
    int m_seenInFOV; // +0x130
    int m_forcedActive; // +0x134
};
