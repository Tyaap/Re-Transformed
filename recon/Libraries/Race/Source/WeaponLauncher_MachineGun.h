#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"

class WeaponLauncher_MachineGun : public WeaponLauncherBase
{
public:
    virtual void Update(float) override; // 0x00816400
    virtual void OnUpdateInventory(int) override; // 0x0068CB30
    virtual int OnWeaponNeedsDebounce() override; // 0x0045FC10
    virtual int OnDerivedWantsLaunch() override; // 0x008163E0

    WeaponLauncher_MachineGun();  // 0x00816460 [vtable-ref]

    float m_fireTimer; // +0x3C0
    int m_wantsLaunch; // +0x3C4
};
