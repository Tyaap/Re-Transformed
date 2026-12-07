#pragma once
#include "SeCore/Common/SePtr.h"
#include "MachineGunPSystem.h"

class WeaponLaunchProperties;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponObject_MachineGun
{
public:
    class Params;
    void LoopThroughTracers(void (WeaponObject_MachineGun::*callback)(const SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, unsigned int *), float dt);
    static void GetWeaponLauncherPosition(Racer* racer, SlSimdMath::SlVector4& position);
    void TestCollision(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int*);  // 0x006F73D0 [scored]
    // LoopThroughTracers(void (WeaponObject_MachineGun::*)(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int*), float);  // 0x006F7A10
    void TestCollisions(float);  // 0x006F7B00
    static void GetWeaponTargetPosition(Racer*, SlSimdMath::SlVector4&, float&, float, Racer*&);  // 0x006F7BE0
    void SpawnBullet(float);  // 0x006F7E00
    void OnWorldUpdate(float);  // 0x006F8720
    void Update(float);  // 0x006F87B0
    void OnHitObject(Racer*);  // 0x006F87D0
    void CreateEffects(Racer*);  // 0x006F8840
    void DestroyEffects();  // 0x006F8BF0
    WeaponObject_MachineGun();  // 0x006F8D00
    ~WeaponObject_MachineGun();  // 0x006F8D90
    void Init(WeaponLaunchProperties*);  // 0x006F8E10
    void Destroy();  // 0x006F8E30

    WeaponObject * m_pWeapon; // +0x0
    SePtr<SeInstanceParticleSystemNode > m_pTracer; // +0x4
    SePtr<SeInstanceParticleSystemNode > m_pFlash; // +0xC
    int m_side; // +0x14
    unsigned int m_liveTracers; // +0x18
    int m_needsFirstUpdate; // +0x1C
    MachineGunPSystem m_impacts; // +0x20
};

extern WeaponObject_MachineGun::Params g_WeaponObject_MachineGun_params;   // 0x00B6B874
