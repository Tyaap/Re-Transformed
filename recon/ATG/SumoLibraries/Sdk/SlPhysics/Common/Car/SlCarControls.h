#pragma once
// CarControls: split out of Race/Source/Racer.h (f898). File name Guessed: beside its .cpp on the Wii U.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"

class CarControls
{
public:
    ~CarControls();
    CarControls();
    void SetBoost(float);
    void Reset() { m_throttleAxis = 0.0f; m_gear = 0; m_brakeAxis = 0.0f; m_stepFlags = 0; m_clutchAxis = 0.0f; m_steerMode = 0; m_reverseAxis = 0.0f; m_steerAxis = 0.0f; m_smoothedSteer = 0.0f; m_handbrakeAxis = 0.0f; m_throttleTarget = 0.0f; m_clutch = 0.0f; m_reverse = 0.0f; m_brakeTarget = 0.0f; m_steer = 0.0f; m_handbrake = 0.0f; m_boost = 0.0f; m_drift = 0.0f; m_steerScale = 1.0f; m_throttleAssist = 0.0f; }  // inline (no PC copy: in line in CarRollingRoad::DoRollingRoad)
    void SetHandbrake(float);  // 0x004AF0B0
    void ClampBrake();  // 0x004AF0F0
    void SetThrottleAxis(float);  // 0x004D6360
    void SetSteerAxis(float);  // 0x004D63A0
    void SetBrakeAxis(float);  // 0x004D63F0
    // ~CarControls();  // 0x004D6430
    void UpdateSetup();  // 0x004D6440
    void UpdateControls(float, const CarControlsUpdateParams&, ::ePlatformControlType);  // 0x004D64D0
    void SetThrottleTarget(float);  // 0x004D84A0
    void SetBrakeTarget(float);  // 0x004D84E0
    void SetSteer(float);  // 0x006B1FE0
    void SetDrift(float);  // 0x006B2030

    CarControlSetup * m_pSetup; // +0x0
    float m_throttleAxis; // +0x4
    float m_brakeAxis; // +0x8
    float m_clutchAxis; // +0xC
    float m_reverseAxis; // +0x10
    float m_steerAxis; // +0x14
    float m_handbrakeAxis; // +0x18
    int m_gear; // +0x1C
    float m_throttleTarget; // +0x20
    float m_clutch; // +0x24
    float m_reverse; // +0x28
    float m_brakeTarget; // +0x2C
    float m_steer; // +0x30
    float m_handbrake; // +0x34
    float m_boost; // +0x38
    float m_drift; // +0x3C
    float m_throttleAssist; // +0x40
    unsigned int m_stepFlags; // +0x44
    unsigned int m_flags; // +0x48
    float m_smoothedSteer; // +0x4C
    float m_steerScale; // +0x50
    unsigned int m_steerMode; // +0x54
    float m_handbrakeRate; // +0x58
    float m_restoreSteerRate; // +0x5C
    float m_steerRate; // +0x60
    float m_pedalRate; // +0x64
    char m_unknown68[0x4]; // up to the class size 0x6C
};
