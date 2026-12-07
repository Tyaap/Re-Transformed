#pragma once
// Hand-written. One weapon slot of a racer's Inventory (16 bytes; five per context, four contexts): the weapon type (-1 when
// empty), its shots, the launcher made for it and whether it was stocked automatically.
// Known from Inventory's accesses. Assumed: the names.
class WeaponLauncherBase;

struct InventorySlot
{
	// empty (the original's Inventory::InventorySlot::InventorySlot)
	// m_shots is stored first, then the rest in order: m_shots alone is initialised, the others are assigned in the body
	InventorySlot() : m_shots(0)
	{
		m_weapon = -1;
		m_pLauncher = 0;
		m_autoStocked = 0;
	}

	int m_weapon;                           // +0x0 -1 when empty
	unsigned int m_shots;                   // +0x4
	WeaponLauncherBase* m_pLauncher;      // +0x8
	unsigned int m_autoStocked;             // +0xC
};
