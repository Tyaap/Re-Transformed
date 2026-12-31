#pragma once
#include "WeaponLauncherManager.h"

class WeaponLaunchProperties;
#include "Libraries/Race/Source/WeaponSetup_RCHomingMissile.h"

class WeaponLauncher_RCHomingMissile : public WeaponLauncherBase
{
public:
	virtual void OnCreate() override; // 0x00816490
	virtual void UpdateMultiShot(WeaponLaunchProperties&) override; // 0x00816580
	virtual void OnLaunch(unsigned int) override; // 0x00816520
	virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x008164B0

	WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* GetSetup();

	WeaponLauncher_RCHomingMissile();  // 0x00816800

	int m_uShotIndex; // +0x3C0
};
