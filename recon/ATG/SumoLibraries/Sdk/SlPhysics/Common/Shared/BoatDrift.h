#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlArcadeDriftBaseClass.h"

class BoatDriftSetup;
class BoatPhysics;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
// Guessed: the names (behaviour; no symbol or string names them). The arcade drift step in m_state.
enum BoatDriftState
{
    BoatDriftState_None = 0,
    BoatDriftState_WaitingForWater = 1,  // mid-air starts not allowed
    BoatDriftState_Entering = 2,
    BoatDriftState_Sliding = 3,
    BoatDriftState_Ending = 4,
};

class BoatDrift : public SlArcadeDriftBase
{
public:
    virtual void Reset();  // 0x004A83A0 (vtable 0x00AB0DCC slot 1)
    void InternalReset();
    bool IsDrifting() const;
    explicit BoatDrift(BoatPhysics *boat);  // 0x004A82C0 (this in EAX, the boat in ESI on the PC)
    void CalcForces(float dt);
    void CalcForcesPreUpdate();
    bool GetCanStartDrift();
    void CalcForcesIsDrifting(float dt);
    void CalculateMaintainSlideAngle();
    void UpdateVelocity(float dt);
    // IsDrifting() const;  // 0x004A82A0
    // BoatDrift(BoatPhysics*);  // 0x004A82C0
    // Reset();  // 0x004A83A0
    // CalcForces(float);  // 0x004A83F0
    // CalcForcesPreUpdate();  // 0x004A8790
    // CalcForcesIsDrifting(float);  // 0x004A89C0
    // UpdateVelocity(float);  // 0x004A8BC0
    // CalculateMaintainSlideAngle();  // 0x004A93E0
    // GetCanStartDrift();  // 0x004A9470
    void ForceEndDrift(unsigned int);  // 0x004A9510

    BoatPhysics * m_pBoat; // +0x34
    const BoatDriftSetup * m_pSetup; // +0x38
    float m_driftInput; // +0x3C
    float m_steerInput; // +0x40
    float m_throttleInput; // +0x44
    float m_speedMph; // +0x48
    float m_totalDriftTime; // +0x4C
    float m_driftTime; // +0x50
    float m_queuedDirection; // +0x54
    BoatDriftState m_state; // +0x58
    int m_driftReleased; // +0x5C
    int m_isDrifting; // +0x60
    int m_chainCount; // +0x64
    SlSimdMath::SlVector4 m_up; // +0x70
    SlSimdMath::SlVector4 m_forward; // +0x80
    SlSimdMath::SlVector4 m_right; // +0x90
    SlSimdMath::SlVector4 m_velocityOnWater; // +0xA0
    SlSimdMath::SlVector4 m_planeVelocity; // +0xB0
    SlSimdMath::SlVector4 m_flow; // +0xC0
    float m_driftDirection; // +0xD0
    float m_yawRate; // +0xD4
    float m_slideAngle; // +0xD8
    float m_lastCorrection; // +0xDC
};
