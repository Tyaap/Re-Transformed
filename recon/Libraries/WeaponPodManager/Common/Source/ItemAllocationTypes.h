#pragma once
// Hand-written. The allocation tables of ItemAllocation (WeaponPodManager+0xFC): one table per
// game mode sheet, each a list of 0x91C-byte records (one per racer group), found through the
// mode entries by the current game mode's hash.
// Guessed: the type names and the meaning of the element fields; not verified against the
// running game.

// one weapon chance of a record (12 bytes)
struct ItemAllocElement
{
	float m_chance;                                     // +0x00
	int m_weaponType;                                   // +0x04
	unsigned int m_value;                               // +0x08
};

// one record of an allocation table (0x91C bytes)
struct ItemAllocTable
{
	void* m_pSheet;                                     // +0x000 the sheet data
	unsigned int m_sheetHeader;                         // +0x004
	int m_active;                                       // +0x008
	ItemAllocElement m_elements[8][15];               // +0x00C
	unsigned int m_maxCount[55];                        // +0x5AC per weapon type
	float m_cooldownTime[55];                           // +0x688 per weapon type
	float m_lastAllocTime[55];                          // +0x764 per weapon type (< 0: never)
	float m_initialCooldown[55];                        // +0x840 per weapon type
};

// a game mode's table (16 bytes)
struct ItemAllocModeEntry
{
	unsigned int m_modeHash;                            // +0x00
	unsigned int m_sheetHash;                           // +0x04
	unsigned int m_tableIndex;                          // +0x08
	unsigned int m_extra;                               // +0x0C
};

// a cell name of the sheets, with what it stands for (the weapon and how many)
struct ItemAllocWeaponName
{
	const char* m_name;                                                 // +0x00
	unsigned int m_hash;                                                // +0x04
	int m_weaponType;                                                   // +0x08
	unsigned int m_value;                                               // +0x0C
};
