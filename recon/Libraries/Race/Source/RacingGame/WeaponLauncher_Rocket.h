#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"

class WeaponLaunchProperties;
namespace SlSimdMath { class SlVector4; }

class WeaponLauncher_Rocket : public WeaponLauncherBase
{
public:
    virtual void OnCreate() override; // 0x008152B0
    virtual SlSimdMath::SlVector4 GetDirection(int) override; // 0x00815700
    virtual void UpdateMultiShot(WeaponLaunchProperties&) override; // 0x008153D0
    virtual void OnLaunch(unsigned int) override; // 0x00815A20
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x00815CD0

    int IsTargetedByGroup(int, int);  // 0x008152D0
    WeaponLauncher_Rocket();  // 0x00815AA0 [vtable-ref]

    int m_inFlightA; // +0x3C0
    int m_inFlightB; // +0x3C4
};

class WeaponLauncher_AllStarRocket : public WeaponLauncher_Rocket
{
public:
    virtual void OnCreate() override; // 0x00815370
    virtual void OnDestroy(unsigned int) override; // 0x00816280
    virtual void OnAllocate() override; // 0x00815FF0
    virtual int ReadyToDestroy() override; // 0x008153B0
    virtual void Update(float) override; // 0x00816010
    virtual void OnReload() override; // 0x008153A0
    virtual int OnLaunchRequested() override; // 0x00816040
    virtual int OnUpdatePendingLaunch() override; // 0x008153C0
    virtual int IsAbleToReload() const override; // 0x00816060

    WeaponLauncher_AllStarRocket();  // 0x00815B60 [vtable-ref]
    // ~WeaponLauncher_AllStarRocket();  // 0x00815BD0

    WeaponLauncherAllStarEffects m_allStarEffects; // +0x3D0
};
