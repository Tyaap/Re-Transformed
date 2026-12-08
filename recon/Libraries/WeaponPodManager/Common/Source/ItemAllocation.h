#pragma once
#include "ItemAllocationTypes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"

class Racer;

class ItemAllocation
{
public:
	typedef ItemAllocTable AllocTable;
	int HasCooldownExpired(const ItemAllocTable* tables, unsigned int index, WeaponType weaponType) const;  // 0x004925F0
	int GetWeaponType(char* name, unsigned int& value);
	void RefreshCooldownTime(Racer* racer);  // 0x00492660
	int GetMaxCount(Racer* racer) const;  // 0x004926C0
	void GetTableIDandIndex(Racer* racer, unsigned int& tableId, unsigned int& index) const;  // 0x00492710
	ItemAllocation();  // 0x004918F0
	void Reset();  // 0x00491ED0
	~ItemAllocation();  // 0x00491930
	void Update();  // 0x00492010
	int GetWeaponForPlayer(Racer*, unsigned int&);  // 0x00492790
	int GetRandomItem(unsigned int, unsigned int, int, const Racer&, unsigned int&);  // 0x004923F0
	int GetItem(float, unsigned int, unsigned int, unsigned int&);  // 0x004928D0
	void Initialise(ItemAllocTable&, Worksheet*, int);  // 0x00491990
	int ProcessWorksheet(Worksheet*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00492210
	void SortRow(ItemAllocElement*);  // 0x00492360
	static unsigned int GetGameModeHash();  // 0x00491FE0
	const ItemAllocModeEntry* FindModeSheetByModeHash(unsigned int) const;
	unsigned int FindAllocTableByModeHash(unsigned int) const;
	int GetNumActiveWeapons(int);  // 0x00491F40

	unsigned int m_loaded; // +0x0
	ItemAllocTable* m_pTables[128]; // +0x4
	ItemAllocModeEntry m_modes[128]; // +0x204
	unsigned int m_numTables; // +0xA04
	float m_time; // +0xA08
};
