#pragma once
#include "Libraries/Race/Source/SecondaryScreenManager.h"

class PursuitVehicle;

class PursuitWeaponUI : public SecondaryScreenManager::TouchCallback
{
public:
	virtual ~PursuitWeaponUI(); // 0x008902F0
	virtual void OnTouch(unsigned int, float, float, int) override; // 0x0088FB40

	void UpdateAmmoTurnOn(unsigned int slot);  // 0x0088F840
	void UpdateAmmoTurnOff(unsigned int slot);  // 0x0088F970
	void UpdateHealth();  // 0x0088FAA0
	void Reset();  // 0x0088FBB0
	void SetWeaponUsable(unsigned int weapon);  // 0x0088FC10
	int IsChangeWeaponFinished();  // 0x0088FD20
	void ChangeWeapon(unsigned int weapon);  // 0x0088FE20
	void Fire(unsigned int cannon);  // 0x0088FF60
	int IsFireReloadFinished();  // 0x0088FFF0
	void ReloadWeapon();  // 0x00890010
	void ReloadWeaponOff();  // 0x00890040
	void ReloadBlendUpdate(float deltaTime);  // 0x00890070
	PursuitWeaponUI();  // 0x00890180
	void ReloadBlend(unsigned int, float duration);  // 0x00890380

	float m_reloadDuration; // +0x4
	float m_reloadTime; // +0x8
	PursuitVehicle* m_pVehicle; // +0xC
};
