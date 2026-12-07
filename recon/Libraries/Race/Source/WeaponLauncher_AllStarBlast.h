#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"
#include "WeaponLauncher_Blast.h"

class WeaponLauncher_AllStarBlast : public WeaponLauncher_Blast
{
public:
    virtual void OnCreate() override; // 0x00816820
    virtual void OnDestroy(unsigned int) override; // 0x00816970
    virtual ~WeaponLauncher_AllStarBlast(); // 0x00816AA0
    virtual void OnAllocate() override; // 0x00816840
    virtual int ReadyToDestroy() override; // 0x00816900
    virtual void Update(float) override; // 0x008168B0
    virtual void OnLaunch(unsigned int) override; // 0x00816860
    virtual void OnReload() override; // 0x008168F0
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x00815CD0
    virtual int OnLaunchRequested() override; // 0x00816940
    virtual int OnUpdatePendingLaunch() override; // 0x00816960
    virtual int IsAbleToReload() const override; // 0x008168E0

    WeaponLauncher_AllStarBlast();  // 0x00816980 [file-fp]
    // ~WeaponLauncher_AllStarBlast();  // 0x008169F0

    WeaponLauncherAllStarEffects m_allStarEffects; // +0x3C0
};
