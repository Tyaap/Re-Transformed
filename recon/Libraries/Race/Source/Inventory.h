#pragma once
#include "InventorySlot.h"
#include "inventory_context.h"
#include "ServiceBase.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class Message;
class Racer;

class Inventory : public ServiceBase
{
public:
	virtual ~Inventory(); // 0x006CBDC0
	virtual void OnMsg(Message*) override; // 0x006CC090
	virtual void InitialiseService(); // 0x006CBEF0
	virtual void SetServiceObject(void* object); // 0x006CB810

	static InventorySlot m_sSharedSlot;

	void Reset();  // 0x006CB6C0
	void SetNumShots(int slotIndex, WeaponType type, int amount);  // 0x006CB770
	bool IsHoldingWeapon(int weapon);  // 0x006CB7F0
	void OnTransform(inventory_context from, inventory_context to);  // 0x006CB820
	void SetTotalSlots(inventory_context context, int count);  // 0x006CB990
	void NextFilledSlot();  // 0x006CB9D0
	int GetNumUsedSlots();  // 0x006CBA20
	int GetNumShotsInSlot(int index);  // 0x006CBA50
	int GetWeaponInSlot(int index) const;  // 0x006CBA90
	int GetWeaponAutoStockedInSlot(int index);  // 0x006CBAC0
	WeaponLauncherBase* GetCurrentWeaponLauncher();  // 0x006CBAF0
	int IsWeaponReplaceableBySuperPickup() const;  // 0x006CBB20
	Inventory();  // 0x006CBB80
	void ExposeVariables() const;  // 0x006CBBC0
	int GetFreeSlot(unsigned int& slotIndex, WeaponType type);  // 0x006CBC40
	int AllowPickup();  // 0x006CBCF0
	void ChangeHUDPrimaryWeapon(int weapon, int shots, unsigned int flag);  // 0x006CBD50
	bool HasEmptySlot(WeaponType type);  // 0x006CBE70
	void UpdateHUD(unsigned int flag) const;  // 0x006CBE90
	int AddWeapon(int weapon, unsigned int shots, Racer* previousOwner, unsigned int autoStocked, unsigned int hudFlags);  // 0x006CBF10
	void SetActiveContext(inventory_context context);  // 0x006CC110
	void RemoveWeapon(int index);  // 0x006CC180
	void SendToShared();  // 0x006CC240
	void GetFromShared(InventorySlot* record, int clear);  // 0x006CC290
	void WeaponUsed(int count);  // 0x006CC310
	void ClearEmptySlot();  // 0x006CC3A0
	void ShareWeapon();  // 0x006CC3D0

	InventorySlot m_slots[4][5]; // +0x14
	int m_totalSlots[4]; // +0x154
	int m_selectedSlot[4]; // +0x164
	bool m_initialised; // +0x174
	int m_infiniteAmmo[4]; // +0x178
	unsigned char m_unknown188; // +0x188
	Racer* m_pOwner; // +0x18C
	int m_context; // +0x190
	float m_reloadTimer; // +0x194
	int m_hudEnabled; // +0x198
	int m_lastRemoved; // +0x19C
};
