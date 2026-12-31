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
	void LoopThroughTracers(void (WeaponObject_MachineGun::*callback)(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int*), float dt);  // 0x006F7A10
	static void GetWeaponLauncherPosition(Racer* racer, SlSimdMath::SlVector4& position);
	void TestCollision(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, unsigned int* hit);  // 0x006F73D0
	void TestCollisions(float dt);  // 0x006F7B00
	static void GetWeaponTargetPosition(Racer* racer, SlSimdMath::SlVector4& position, float& distance, float dt, Racer*& target);  // 0x006F7BE0
	void SpawnBullet(float dt);  // 0x006F7E00
	void OnWorldUpdate(float dt);  // 0x006F8720
	void Update(float elapsed);  // 0x006F87B0
	void OnHitObject(Racer* racer);  // 0x006F87D0
	void CreateEffects(Racer* racer);  // 0x006F8840
	void DestroyEffects();  // 0x006F8BF0
	WeaponObject_MachineGun();  // 0x006F8D00
	~WeaponObject_MachineGun();  // 0x006F8D90
	void Init(WeaponLaunchProperties* properties);  // 0x006F8E10
	void Destroy();  // 0x006F8E30

	WeaponObject* m_pWeapon; // +0x0
	SePtr<SeInstanceParticleSystemNode> m_pTracer; // +0x4
	SePtr<SeInstanceParticleSystemNode> m_pFlash; // +0xC
	int m_side; // +0x14
	unsigned int m_liveTracers; // +0x18
	int m_needsFirstUpdate; // +0x1C
	MachineGunPSystem m_impacts; // +0x20
	double m_sweptTime;  // not in the original: the tracers' stepped time the last sweep reached (OnWorldUpdate)

	static WeaponObject_MachineGun::Params ms_setup;  // 0x00B6B874
};
