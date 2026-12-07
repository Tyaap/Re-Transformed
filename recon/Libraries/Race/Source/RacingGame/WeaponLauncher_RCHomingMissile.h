#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"

class WeaponLaunchProperties;
struct RCHomingVehicleSetup;

class WeaponLauncher_RCHomingMissile : public WeaponLauncherBase
{
public:
    virtual void OnCreate() override; // 0x00816490
    virtual void UpdateMultiShot(WeaponLaunchProperties&) override; // 0x00816580
    virtual void OnLaunch(unsigned int) override; // 0x00816520
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x008164B0

    RCHomingVehicleSetup* GetSetup();  // no PC copy (inlined at its three uses)

    WeaponLauncher_RCHomingMissile();  // 0x00816800 [vtable-ref]

    int m_uShotIndex; // +0x3C0
};
