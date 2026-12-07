#pragma once
#include "ItemAllocationTypes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"

class Racer;

class ItemAllocation
{
public:
    typedef ItemAllocTable AllocTable;
    int HasCooldownExpired(const ItemAllocTable *tables, unsigned int index, WeaponType weaponType) const;
    int GetWeaponType(char *name, unsigned int &value);  // no PC copy (in line)
    void RefreshCooldownTime(Racer *racer);
    int GetMaxCount(Racer *racer) const;
    void GetTableIDandIndex(Racer *racer, unsigned int &tableId, unsigned int &index) const;
    ItemAllocation();
    void Reset();
    ~ItemAllocation();
    void Update();
    int GetWeaponForPlayer(Racer *, unsigned int &);
    int GetRandomItem(unsigned int, unsigned int, int, const Racer &, unsigned int &);
    int GetItem(float, unsigned int, unsigned int, unsigned int &);
    void Initialise(ItemAllocTable &, Worksheet *, int);
    int ProcessWorksheet(Worksheet *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
    void SortRow(ItemAllocElement *);
    static unsigned int GetGameModeHash();  // 0x00491FE0
    const ItemAllocModeEntry* FindModeSheetByModeHash(unsigned int) const;  // no PC copy (in line)
    unsigned int FindAllocTableByModeHash(unsigned int) const;  // no PC copy (in line)
    // ItemAllocation();  // 0x004918F0
    // ~ItemAllocation();  // 0x00491930
    // Initialise(ItemAllocTable&, Worksheet*, int);  // 0x00491990
    // Reset();  // 0x00491ED0
    int GetNumActiveWeapons(int);  // 0x00491F40 [fp-callees]
    // Update();  // 0x00492010
    // ProcessWorksheet(Worksheet*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00492210
    // SortRow(ItemAllocElement*);  // 0x00492360
    // GetRandomItem(unsigned int, unsigned int, int, const Racer&, unsigned int&);  // 0x004923F0
    // HasCooldownExpired(ItemAllocTable const *, unsigned int, unsigned int);  // 0x004925F0
    // RefreshCooldownTime(Racer *);  // 0x00492660
    // GetMaxCount(Racer *);  // 0x004926C0
    // GetTableIDandIndex(Racer *, unsigned int &, unsigned int &);  // 0x00492710
    // GetWeaponForPlayer(Racer*, unsigned int&);  // 0x00492790
    // GetItem(float, unsigned int, unsigned int, unsigned int&);  // 0x004928D0

    unsigned int m_loaded; // +0x0
    ItemAllocTable * m_pTables[128]; // +0x4
    ItemAllocModeEntry m_modes[128]; // +0x204
    unsigned int m_numTables; // +0xA04
    float m_time; // +0xA08
};
