#pragma once
#include "RCHomingVehicleSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponAutoAimSetup.h"

class SlXMLAttribute;

class WeaponSetup_RCHomingMissile
{
public:
    WeaponSetup_RCHomingMissile();
    // ~WeaponSetup_RCHomingMissile();  // 0x006CC610
    // WeaponSetup_RCHomingMissile();  // 0x007F2FC0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B4310

    unsigned int m_renderDebug; // +0x0
    float m_time; // +0x4
    float m_collisionRadius; // +0x8
    float m_driftLaunchAngle; // +0xC
    unsigned int m_explodeOnWallCollsion; // +0x10
    RCHomingVehicleSetup m_car; // +0x14
    RCHomingVehicleSetup m_boat; // +0xDC
    RCHomingVehicleSetup m_plane; // +0x1A4
    WeaponAutoAimSetup m_autoAim; // +0x26C
};
