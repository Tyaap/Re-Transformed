#pragma once
#include "SlPhysics/Common/Shared/SlArcadeDriftBaseClass.h"

class SlAeroplane;
class SlAeroplaneSetup;

// Base class given by hand (docs/Overrides.csv).
// Guessed: the names (behaviour; no symbol or string names them). The arcade drift step in m_state.
enum AeroplaneDriftState
{
    AeroplaneDriftState_None = 0,
    AeroplaneDriftState_Entering = 1,
    AeroplaneDriftState_Drifting = 2,
    AeroplaneDriftState_Ending = 3,
};

class SlAeroplaneDrift : public SlArcadeDriftBase
{
public:
    void UpdateTilt(float);
    explicit SlAeroplaneDrift(SlAeroplane *plane);  // 0x004A7A50 (this in EAX, the plane in ESI on the PC)
    void UpdateDriftRates(float dt);
    virtual void Reset();
    void UpdateInputs();
    void Update(float dt);
    int CanStartDrift() const;
    // SlAeroplaneDrift(SlAeroplane*);  // 0x004A7A50
    // Reset();  // 0x004A7B00
    // UpdateInputs();  // 0x004A7B60
    // Update(float);  // 0x004A7C60
    void ForceEndDrift(unsigned int);  // 0x004A7FD0
    // UpdateDriftRates(float);  // 0x004A8000
    // CanStartDrift();  // 0x004A8230

    SlAeroplane * m_pPlane; // +0x34
    SlAeroplaneSetup * m_pSetup; // +0x38
    float m_driftInput; // +0x3C
    float m_throttle; // +0x40
    float m_stick; // +0x44
    float m_pitchInput; // +0x48
    float m_driftRequest; // +0x4C
    float m_driftDirection; // +0x50
    AeroplaneDriftState m_state; // +0x54
    int m_released; // +0x58
    float m_exitBlend; // +0x5C
    float m_rollBlend; // +0x60
    float m_stateTime; // +0x64
    float m_enterTime; // +0x68
    float m_totalDriftTime; // +0x6C
    int m_restarts; // +0x70
    float m_speedBlend; // +0x74
    float m_pitchTurnScale; // +0x78  Guessed: the name.
    float m_driftSpeed; // +0x7C
    float m_driftRate; // +0x80
    int m_drifting; // +0x84
    float m_driftRoll; // +0x88
    float m_driftRollRate; // +0x8C
    float m_tilt; // +0x90
    float m_pitchTrim; // +0x94
    float m_tiltSpeed; // +0x98
};
