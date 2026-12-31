#pragma once
#include "ItemAllocationTypes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"

class Racer;

class ItemAllocation
{
public:
	typedef AllocTable AllocTable;
	int HasCooldownExpired(const AllocTable* tables, unsigned int index, WeaponType weaponType) const;  // 0x004925F0
	int GetWeaponType(char* name, unsigned int& value);
	void RefreshCooldownTime(Racer* racer);  // 0x00492660
	int GetMaxCount(Racer* racer) const;  // 0x004926C0
	void GetTableIDandIndex(Racer* racer, unsigned int& tableId, unsigned int& index) const;  // 0x00492710
	ItemAllocation();  // 0x004918F0
	void Reset();  // 0x00491ED0
	~ItemAllocation();  // 0x00491930
	void Update();  // 0x00492010
	int GetWeaponForPlayer(Racer* racer, unsigned int& count);  // 0x00492790
	int GetRandomItem(unsigned int tableIndex, unsigned int band, int lastWeapon, const Racer& racer, unsigned int& count);  // 0x004923F0
	int GetItem(float roll, unsigned int tableIndex, unsigned int band, unsigned int& count);  // 0x004928D0
	void Initialise(AllocTable& table, Worksheet* sheet, int record);  // 0x00491990
	int ProcessWorksheet(Worksheet* sheet, unsigned int sheetHash, unsigned int modeHash, unsigned int allowSameTwice, unsigned int tableIndex,
		unsigned int modeIndex);  // 0x00492210
	void SortRow(ItemAllocElement* row);  // 0x00492360
	static unsigned int GetGameModeHash();  // 0x00491FE0
	const ItemAllocModeEntry* FindModeSheetByModeHash(unsigned int modeHash) const;
	unsigned int FindAllocTableByModeHash(unsigned int modeHash) const;
	int GetNumActiveWeapons(int weaponType);  // 0x00491F40

	unsigned int m_loaded; // +0x0
	AllocTable* m_pTables[128]; // +0x4
	ItemAllocModeEntry m_modes[128]; // +0x204
	unsigned int m_numTables; // +0xA04
	float m_time; // +0xA08
};
