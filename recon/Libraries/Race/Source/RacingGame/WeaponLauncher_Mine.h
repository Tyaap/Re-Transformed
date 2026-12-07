#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"

class WeaponLaunchProperties;
namespace SlSimdMath { class SlVector4; }

class WeaponLauncher_Mine : public WeaponLauncherBase
{
public:
    virtual void OnCreate() override; // 0x00815CB0
    virtual SlSimdMath::SlVector4 GetDirection(int) override; // 0x00815D50
    virtual void UpdateMultiShot(WeaponLaunchProperties&) override; // 0x00816070
    virtual void OnLaunch(unsigned int) override; // 0x00815D00
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x00815CD0

    WeaponLauncher_Mine();  // 0x00816290 [vtable-ref]

    int m_shot; // +0x3C0
};

class WeaponLauncher_AllStarMine : public WeaponLauncher_Mine
{
public:
    virtual void OnCreate() override; // 0x00815FD0
    virtual void OnDestroy(unsigned int) override; // 0x00816280
    virtual void OnAllocate() override; // 0x00815FF0
    virtual int ReadyToDestroy() override; // 0x008153B0
    virtual void Update(float) override; // 0x00816010
    virtual void OnReload() override; // 0x008153A0
    virtual int OnLaunchRequested() override; // 0x00816040
    virtual int OnUpdatePendingLaunch() override; // 0x008153C0
    virtual int IsAbleToReload() const override; // 0x00816060

    WeaponLauncher_AllStarMine();  // 0x00816370 [vtable-ref]

    WeaponLauncherAllStarEffects m_allStarEffects; // +0x3D0
};
