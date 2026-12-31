#pragma once
#include "GenericWeaponEffect.h"
#include "WeaponEffect_Base.h"
#include "WeaponType.h"
#include "Libraries/Race/Source/GenHashTable_GameEffectHashes.h"

class Racer;
class WeaponEffectSetup;
class WeaponSetup_Explosion;

class WeaponEffect_Explosion : public WeaponEffect_Base
{
public:
	virtual ~WeaponEffect_Explosion() {} // 0x007F8FA0
	virtual void InitialiseService() override; // 0x007F7940
	virtual void UpdateService(float) override; // 0x008B64B0
	virtual void Reset() override; // 0x007F7A00
	virtual void EffectEnabled() override; // 0x007F7D30
	virtual void UpdateEffect(float) override; // 0x007F7980
	virtual void InitialiseSetupParams(WeaponEffectSetup*) override; // 0x007F7A30
	virtual unsigned int GetSlowdownHalved(int) override; // 0x007F7B00
	virtual float FilterAccn(float value); // 0x008B6520

	void SetExplosionData(Racer* owner, WeaponType type, WeaponType secondaryType, const WeaponSetup_Explosion* setup);  // 0x007F7AC0
	void DoBlastRepel();  // 0x007F7B20
	void TriggerStatusEffects();  // 0x007F7CB0
	WeaponEffect_Explosion()  // 0x007F8F40
		: WeaponEffect_Base(GameEffectHash_None)
	{
	}

	unsigned int m_bHitBlocked; // +0xA0
	unsigned int m_bDetonated; // +0xA4
	unsigned int m_collisionKind; // +0xA8
	Racer* m_pOwner; // +0xAC
	int m_weaponType; // +0xB0
	unsigned int m_secondaryType; // +0xB4
	const WeaponSetup_Explosion* m_pExplosionSetup; // +0xB8
	GenericWeaponEffect m_embeddedGenericEffect; // +0xBC
};
