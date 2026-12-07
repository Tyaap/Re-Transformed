#pragma once
#include "eDriveMode.h"

class RacerAnimInputs
{
public:
    ::eDriveMode m_driveMode; // +0x0
    int m_vehicleType; // +0x4
    float m_steer; // +0x8
    float m_throttle; // +0xC
    float m_brake; // +0x10
    float m_driftTime; // +0x14
    float m_driftDirection; // +0x18
    float m_speed; // +0x1C
    int m_spinType; // +0x20
    int m_previousVehicle; // +0x24
    int m_nextVehicle; // +0x28
    int m_racerIndex; // +0x2C
    int m_spinDirection; // +0x30
    unsigned int m_animOverride; // +0x34
    int m_reaction; // +0x38
};
