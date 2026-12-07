#pragma once
// BoatControls: split out of Race/Source/Racer.h (f898). File name Guessed: beside its .cpp on the Wii U.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"

class BoatControls
{
public:
    void UpdateSetup();
    void Update(float, float, float, ::ePlatformControlType);
    BoatControls() : m_throttleAxis(0.0f), m_pitchAxis(0.0f), m_brakeAxis(0.0f), m_steerAxis(0.0f), m_boost(0.0f), m_drift(0.0f), m_throttle(0.0f), m_pitch(0.0f), m_brake(0.0f), m_steer(0.0f), m_boostActive(0.0f), m_throttleAssist(0.0f), m_stickSensitivity(0), m_steerReduction(0.0f), m_easedSteer(0.0f), m_steerMode(0) {}
    void SetThrottleAxis(float);  // 0x004CED00
    void SetBrakeAxis(float);  // 0x004CED40
    void SetSteerAxis(float);  // 0x004CED80
    // UpdateSetup();  // 0x004CEDC0
    // Update(float, float, float, ePlatformControlType);  // 0x004CEE40
    void SetThrottle(float);  // 0x006B2070
    void SetBrake(float);  // 0x006B20B0
    void SetSteer(float);  // 0x006B20F0
    void SetDrift(float);  // 0x006B2130
    void SetBoost(float);  // 0x007BF990

    const BoatControlsSetup * m_pSetup; // +0x0
    float m_throttleAxis; // +0x4
    float m_pitchAxis; // +0x8
    float m_brakeAxis; // +0xC
    float m_steerAxis; // +0x10
    float m_boost; // +0x14
    float m_drift; // +0x18
    float m_throttle; // +0x1C
    float m_pitch; // +0x20
    float m_brake; // +0x24
    float m_steer; // +0x28
    float m_boostActive; // +0x2C
    char m_unknown30[0x4];
    float m_throttleAssist; // +0x34
    float m_stickSensitivity; // +0x38
    float m_steerReduction; // +0x3C
    float m_easedSteer; // +0x40
    unsigned int m_steerMode; // +0x44
    float m_boostRate; // +0x48
    float m_restoreSteerRate; // +0x4C
    float m_steerRate; // +0x50
    float m_throttleRate; // +0x54
    char m_unknown58[0x8]; // up to the class size 0x60
};
