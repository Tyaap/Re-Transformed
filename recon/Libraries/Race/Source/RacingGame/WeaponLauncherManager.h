#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "WeaponFixedPool.h"
#include "Libraries/Race/Source/RacingGame/LauncherTypes.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/WeaponTargetLocator.h"
#include "Libraries/Race/Source/RacingGame/TargetingSystem.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/RacingGame/weapon_locator_positions.h"
#include "Libraries/Race/Source/RacingGame/FixedPoolObjectBase.h"

class Racer;
class WeaponLaunchProperties;
class WeaponLauncherBase;
namespace SlSimdMath { class SlVector4; }

class WeaponLauncherManager
{
public:
    void CreateLaunchers();
    void UpdateRemoteLauncher(Racer*);  // 0x006F8E40
    void DestroyAll();  // 0x006F91D0
    ~WeaponLauncherManager();  // 0x006F9220
    SlSimdMath::SlVector4 GetLauncherDirection(int, Racer*, int);  // 0x006F92B0
    void UpdateMultiShot(WeaponLaunchProperties*);  // 0x006F9350
    void UpdateLauncher(Racer*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x006F93D0 [callgraph2]
    void UpdateInventory(WeaponLaunchProperties*);  // 0x006F9470 [scored]
    WeaponLauncherManager();  // 0x006F97C0
    void Reset();  // 0x006F97F0
    WeaponLauncherBase * Create(int, Racer*);  // 0x006F98A0
    void Destroy(WeaponLauncherBase*);  // 0x006F9900
    void Update(float);  // 0x006F9960 [file-fp]
    WeaponLauncherBase * CreateLauncherType(LauncherTypes);  // 0x006FA910 [callers2]
    // CreateLaunchers();  // 0x006FB290

    WeaponFixedPool<WeaponLauncherBase> m_pool; // +0x0
    WeaponLauncherBase * m_pending[32]; // +0x8
    unsigned int m_numPending; // +0x88
};

class Inventory;
class SeInstanceNode;
class SeInstanceTransformNode;
class SeNodeBase;

class WeaponLauncherBase : public FixedPoolObjectBase<WeaponLauncherBase >
{
public:
    virtual void OnCreate(); // 0x006F99F0
    virtual ~WeaponLauncherBase() {} // 0x008162B0
    virtual void OnAllocate() {} // 0x0075B850
    virtual SlSimdMath::SlVector4 GetPosition(::weapon_locator_positions); // 0x006FAE60
    virtual SlSimdMath::SlVector4 GetDirection(int); // 0x006F8E80
    virtual bool ReadyToLaunch() { return true; } // 0x0052CCC0
    virtual int ReadyToDestroy() { return 1; } // 0x0052CCC0
    virtual int IsRecoiling(); // 0x006F8F60
    virtual Racer * GetTargetedRacer(); // 0x006F9A90
    virtual void Update(float); // 0x006F8EB0
    virtual void UpdateMultiShot(WeaponLaunchProperties&) {} // 0x0068CB30
    virtual void OnLaunch(unsigned int); // 0x006F8E70
    virtual void OnReload() {} // 0x0075B850
    virtual void SetOwner(Racer*); // 0x006FB4A0
    virtual void SetAmmo(unsigned int) {} // 0x0068CB30
    virtual void SetPreviousOwner(Racer*); // 0x006F9A60
    virtual void SetFireHeld(unsigned int, unsigned int); // 0x006F9A70
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int); // 0x006F9EC0
    virtual void CheckForRemoteLaunch() {} // 0x0075B850
    virtual void OnFailedLaunch() {} // 0x0075B850
    virtual void OnUpdateInventory(int); // 0x006F8F80
    virtual int OnLaunchRequested() { return 1; } // 0x0052CCC0
    virtual int OnWeaponNeedsDebounce() { return 1; } // 0x0052CCC0
    virtual int OnDerivedWantsLaunch() { return 0; } // 0x0045FC10
    virtual int OnUpdatePendingLaunch() { return 0; } // 0x0045FC10
    virtual int IsAbleToReload() const { return 1; } // 0x0052CCC0

    int PredictLinearVelocity(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, SlSimdMath::SlVector4&);  // 0x006F8FB0
    unsigned int GetWeaponType(unsigned int) const;  // 0x006F9170 [callgraph3]
    void UpdateDirection();  // 0x006F9520
    void UpdateAutoAim();  // 0x006F9630
    int GetTargetID();  // 0x006F9710
    // ~WeaponLauncherBase();  // 0x006F9AB0
    WeaponLauncherBase();  // 0x006F9C00 [callgraph3]
    SePtr<SeInstanceNode > GetCurrentLaunchLocator(::weapon_locator_positions);  // 0x006F9C90
    SlSimdMath::SlVector4 GetLaunchOffset(::weapon_locator_positions);  // 0x006F9D50
    SePtr<SeInstanceTransformNode > GetLocator(Racer*, ::weapon_locator_positions, ::eVehicleTypes);  // 0x006FAF50
    void SetupWeaponLocators(Racer*);  // 0x006FB330

    unsigned int m_ammoUsed; // +0x4
    unsigned int m_launchCount; // +0x8
    int m_initialised; // +0xC
    int m_hasSetup; // +0x10
    SlSimdMath::SlVector4 m_direction; // +0x20
    Racer * m_pOwner; // +0x30
    unsigned int m_weaponType; // +0x34
    float m_recoilTime; // +0x38
    int m_fireHeld; // +0x3C
    unsigned int m_fireHeldAlt; // +0x40
    float m_recoilTimer; // +0x44
    Inventory * m_pInventory; // +0x48
    WeaponTargetLocator m_targetLocator; // +0x50
    SePtr<SeInstanceNode > m_locators[16]; // +0x320
    SePtr<SeNodeBase > m_targetNode; // +0x3A0
    Racer * m_pPreviousOwner; // +0x3A8
    float m_heldTime; // +0x3AC
    int m_launcherId; // +0x3B0
    int m_pendingLaunch; // +0x3B4
};

class WeaponLauncher_1stPlaceAttack : public WeaponLauncherBase
{
public:
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x006FA1C0

    WeaponLauncher_1stPlaceAttack();  // 0x006FA250
};

class WeaponLauncher_AllStarMove : public WeaponLauncherBase
{
public:
    virtual void CheckForLaunch(unsigned int, unsigned int, unsigned int, unsigned int) override; // 0x006F91A0

    WeaponLauncher_AllStarMove();  // 0x006FA7F0
};
