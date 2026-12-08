#pragma once
// One weapon slot of a racer's Inventory (16 bytes; five per context, four contexts): the weapon type (-1 when empty),
// its shots, the launcher made for it and whether it was stocked automatically. Guessed: the names.
class WeaponLauncherBase;

struct InventorySlot
{
	// starts empty: no weapon, no launcher, not auto-stocked
	InventorySlot() : m_shots(0)
	{
		m_weapon = -1;
		m_pLauncher = 0;
		m_autoStocked = 0;
	}

	int m_weapon; // +0x0 -1 when empty
	unsigned int m_shots; // +0x4
	WeaponLauncherBase* m_pLauncher; // +0x8
	unsigned int m_autoStocked; // +0xC
};
