// GetNumActiveWeapons counts how many weapons of a type exist: the number held in the inventory slots of all active
// racers plus the number the weapon manager has in flight.
// ::ServiceHash_INVENTORY is the id passed to the racer's service list. The
// cooldown helpers (RefreshCooldownTime, GetMaxCount) use kCooldownWeapon (weapon type 3).
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/Inventory.h"
#include "ItemAllocation.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/WTEventInfo.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "ItemAllocationTypes.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "GenHashTable_WeaponPodHashes.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kCooldownWeapon = 3;
	const unsigned int kNumModes = 128;
	const int kNoItem = kWPN_MAX_TYPES;
	// Guessed: the names.
	enum
	{
		kWeapon_LateA = 23,
		kWeapon_LateB = 38
	};
}

extern const ItemAllocWeaponName g_ItemAllocation_weaponNames[50] = {
	{ "Empty", HASH_WeaponPod_Empty, -1, 1 },
	{ "DefaultRandom", HASH_WeaponPod_DefaultRandom, -1, 1 },
	{ "Homing_Land", HASH_WeaponPod_Rocket, 0, 1 },
	{ "Homing_Water", HASH_WeaponPod_Torpedo, 4, 1 },
	{ "Homing_Air", HASH_WeaponPod_Rocket, 0, 1 },
	{ "Boost_Land", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_Water", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_Air", HASH_WeaponPod_Boost, 22, 1 },
	{ "Boost_x2_Land", HASH_WeaponPod_Boost, 22, 2 },
	{ "Boost_x2_Water", HASH_WeaponPod_Boost, 22, 2 },
	{ "Boost_x2_Air", HASH_WeaponPod_Boost, 22, 2 },
	{ "Blast_Land", HASH_WeaponPod_Blast, 30, 1 },
	{ "Blast_Water", HASH_WeaponPod_Blast, 30, 1 },
	{ "Blast_Air", HASH_WeaponPod_Blast, 30, 1 },
	{ "Cannon_Land", HASH_WeaponPod_NonHomingRocket, 9, 3 },
	{ "Cannon_Water", HASH_WeaponPod_WaterIceCannon, 12, 3 },
	{ "Cannon_Air", HASH_WeaponPod_AirIceCannon, 14, 3 },
	{ "Mine_Land", HASH_WeaponPod_Mine, 24, 1 },
	{ "Mine_Water", HASH_WeaponPod_WaterMine, 24, 1 },
	{ "Mine_Air", HASH_WeaponPod_AirMine, 24, 1 },
	{ "Mine_x2_Land", HASH_WeaponPod_Mine, 24, 2 },
	{ "Mine_x2_Water", HASH_WeaponPod_WaterMine, 24, 2 },
	{ "Mine_x2_Air", HASH_WeaponPod_AirMine, 24, 2 },
	{ "Shield_Land", HASH_WeaponPod_Shield, 23, 1 },
	{ "Shield_Water", HASH_WeaponPod_Shield, 23, 1 },
	{ "Shield_Air", HASH_WeaponPod_Shield, 23, 1 },
	{ "Warp_Land", HASH_WeaponPod_Warp, 32, 1 },
	{ "Warp_Water", HASH_WeaponPod_Warp, 32, 1 },
	{ "Warp_Air", HASH_WeaponPod_Warp, 32, 1 },
	{ "FirstPlace_Land", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "FirstPlace_Water", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "FirstPlace_Air", HASH_WeaponPod_FirstPlaceAttack, 3, 1 },
	{ "Flippy_Land", HASH_WeaponPod_Flippy, 17, 1 },
	{ "Flippy_Water", HASH_WeaponPod_Flippy, 17, 1 },
	{ "Flippy_Air", HASH_WeaponPod_Flippy, 17, 1 },
	{ "RCVehicle_Land", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_Water", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_Air", DESC_WeaponPod_RCVehicle, 36, 1 },
	{ "RCVehicle_x2_Land", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "RCVehicle_x2_Water", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "RCVehicle_x2_Air", DESC_WeaponPod_RCVehicle, 36, 2 },
	{ "SuperGlove_Land", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "SuperGlove_Water", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "SuperGlove_Air", HASH_WeaponPod_SuperGlove, 38, 1 },
	{ "Firework_Land", HASH_WeaponPod_Firework, 26, 1 },
	{ "Firework_Water", HASH_WeaponPod_Firework, 26, 1 },
	{ "Firework_Air", HASH_WeaponPod_Firework, 26, 1 },
	{ "AllStarMedal", HASH_WeaponPod_AllStarMedal, -1, 1 },
	{ "Pursuit", HASH_WeaponPod_Pursuit, 39, 2 },
	{ "Time", HASH_WeaponPod_Time, 37, 1 }
};  // 0x00A610D0
extern const char* g_ItemAllocation_columnNames[15] = {
	"Homing", "Boost", "Boost_x2", "Blast",
	"Cannon", "Mine", "Mine_x2", "Shield",
	"Warp", "Flippy", "RCVehicle", "RCVehicle_x2",
	"FirstPlace", "SuperGlove", "Firework"
};  // 0x00BBFAF4 ("Homing", "Boost", ...)
extern const char* g_ItemAllocation_recordSuffixes[3] = { "_Land", "_Water", "_Air" };  // 0x00BBFC54

// the world tour event's name hash, else the current game's mode
unsigned int ItemAllocation::GetGameModeHash()
{
	const int event = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event;
	if (event != -1)
	{
		const WTEventInfo* const info = &GameDatabase::m_pWTEventsInfo[event];
		if (info != 0)
		{
			return info->m_nameHash;
		}
	}
	if (RaceHandler::m_pCurrentGame != 0)
	{
		return RaceHandler::m_pCurrentGame->m_mode;
	}
	return 0;
}

// the mode entry with the hash, 0 when none has it
const ItemAllocModeEntry* ItemAllocation::FindModeSheetByModeHash(unsigned int modeHash) const
{
	for (unsigned int i = 0; i < kNumModes; ++i)
	{
		if (m_modes[i].m_modeHash == modeHash)
		{
			return &m_modes[i];
		}
	}
	return 0;
}

// the table of the mode entry with the hash, 0 when none has it
unsigned int ItemAllocation::FindAllocTableByModeHash(unsigned int modeHash) const
{
	for (unsigned int i = 0; i < kNumModes; ++i)
	{
		if (m_modes[i].m_modeHash == modeHash)
		{
			return m_modes[i].m_tableIndex;
		}
	}
	return 0;
}

int ItemAllocation::GetNumActiveWeapons(int weaponType)
{
	int held = 0;

	for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* racer = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			racer = RaceHandler::m_ppCar[i];
		}

		if (racer == 0)  // not in the original: the test
		{
			continue;
		}

		const ServiceList* const services =
			&racer->m_services;
		Inventory* const inventory = static_cast<Inventory*>(services->GetService(ServiceHash_INVENTORY));

		if (inventory != 0)
		{
			for (int slot = 0; slot != inventory->GetNumUsedSlots(); ++slot)
			{
				if (inventory->GetWeaponInSlot(slot) == weaponType)
				{
					++held;
				}
			}
		}
	}

	WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
	return weapons->GetActiveWeaponsOfType(weaponType) + held;
}

// The cooldown of a weapon type in a record: over once the time since its last allocation passed
// its cooldown time, or (never allocated) once the time passed the initial cooldown.
int ItemAllocation::HasCooldownExpired(const ItemAllocTable* tables, unsigned int index, WeaponType weaponType) const
{
	if (tables != 0)
	{
		if (tables[index].m_lastAllocTime[weaponType] < 0.0f)
		{
			if (m_time > tables[index].m_initialCooldown[weaponType])
			{
				return 1;
			}
		}
		else if (m_time - tables[index].m_lastAllocTime[weaponType] > tables[index].m_cooldownTime[weaponType])
		{
			return 1;
		}
	}
	return 0;
}

void ItemAllocation::RefreshCooldownTime(Racer* racer)
{
	if (racer != 0)
	{
		unsigned int tableId = 0;
		unsigned int index = 0;
		GetTableIDandIndex(racer, tableId, index);
		ItemAllocTable* const tables = m_pTables[tableId];
		if (tables != 0)
		{
			tables[index].m_lastAllocTime[kCooldownWeapon] = m_time;
		}
	}
}

int ItemAllocation::GetMaxCount(Racer* racer) const
{
	unsigned int tableId = 0;
	unsigned int index = 0;
	GetTableIDandIndex(racer, tableId, index);
	const ItemAllocTable* const tables = m_pTables[tableId];
	if (tables != 0)
	{
		return tables[index].m_maxCount[kCooldownWeapon];
	}
	return -1;
}

// the table of the current game mode (the event's name hash, else the current game's mode; 0
// when no mode entry has it) and the record in it (always the first)
void ItemAllocation::GetTableIDandIndex(Racer* racer, unsigned int& tableId, unsigned int& index) const
{
	if (racer == 0)
	{
		return;
	}
	index = 0;
	const ItemAllocModeEntry* const sheet = FindModeSheetByModeHash(GetGameModeHash());
	if (sheet != 0)
	{
		tableId = sheet->m_tableIndex;
		return;
	}
	tableId = 0;
}

// No tables loaded yet: every mode entry empty with its extra word 1.
ItemAllocation::ItemAllocation()
{
	m_loaded = 0;
	for (int i = 0; i < 128; ++i)
	{
		m_modes[i].m_modeHash = 0;
		m_modes[i].m_sheetHash = 0;
		m_modes[i].m_tableIndex = 0;
		m_modes[i].m_extra = 1;
		m_pTables[i] = 0;
	}
	m_numTables = 0;
	m_time = 0.0f;
}

// Every mode entry cleared and its table array (allocated with new[]) freed.
ItemAllocation::~ItemAllocation()
{
	for (int i = 0; i < 128; ++i)
	{
		m_modes[i].m_modeHash = 0;
		m_modes[i].m_sheetHash = 0;
		m_modes[i].m_tableIndex = 0;
		m_modes[i].m_extra = 0;
		if (m_pTables[i] != 0)
		{
			delete[] m_pTables[i];
		}
	}
}

// A restart: every table's last allocation times go back to never (-1), and the time to 0.
void ItemAllocation::Reset()
{
	for (int i = 0; i < 128; ++i)
	{
		ItemAllocTable* const tables = m_pTables[i];
		for (unsigned int index = 0; index < m_numTables; ++index)
		{
			if (tables == 0)
			{
				continue;
			}
			float* const times = tables[index].m_lastAllocTime;
			for (unsigned int type = 0; type < 55; ++type)
			{
				times[type] = -1.0f;
			}
		}
	}
	m_time = 0.0f;
}

// the racer's place in the race scaled to the eight bands of the item tables; 7 without stats
unsigned int ItemAllocation_GetPositionBand(Racer* racer)
{
	const RacerStats* const stats = racer->m_pRacerStats;
	if (stats != 0)
	{
		const float position = static_cast<float>(stats->m_position);
		float last = static_cast<float>(RaceHandler::m_iNumActiveRacers) - 1.0f;
		if (last == 0.0f)
		{
			last = 1.0f;
		}
		const float scaled = 7.0f / last * position;
		const unsigned int band = static_cast<unsigned int>(scaled);
		if (band < 8)
		{
			return band;
		}
	}
	return 7;
}

// The weapon at the roll in the record's position band: its chances run up (the first one the roll is
// not over wins, unused ones are 0); kNoItem without a table.
int ItemAllocation::GetItem(float roll, unsigned int tableIndex, unsigned int band, unsigned int& count)
{
	const ItemAllocTable* const tables = m_pTables[FindAllocTableByModeHash(GetGameModeHash())];
	if (tables != 0 && tables[tableIndex].m_active != 0)
	{
		const ItemAllocElement* const row = tables[tableIndex].m_elements[band];
		for (unsigned int i = 0; i < 15; ++i)
		{
			if (row[i].m_chance != 0.0f && row[i].m_chance >= roll)
			{
				count = row[i].m_value;
				return row[i].m_weaponType;
			}
		}
	}
	count = 0;
	return kNoItem;
}

// Up to 1000 rolls until a weapon passes: not the one last removed (unless the mode allows it twice in
// a row), the two late-race weapons not past 95% of the race, never the first place attack, past its
// cooldown and under its maximum in play (which then limits the count). A pass refreshes its cooldown.
int ItemAllocation::GetRandomItem(unsigned int tableIndex, unsigned int band, int lastWeapon, const Racer& racer, unsigned int& count)
{
	int weapon = -1;
	int found = 0;
	count = 0;
	for (int tries = 1000; tries > 0; )
	{
		--tries;
		const float roll = RandGame.genrand_f32();
		weapon = GetItem(roll, tableIndex, band, count);
		if (weapon >= kNoItem)
		{
			return -1;
		}
		const ItemAllocModeEntry* const mode = FindModeSheetByModeHash(GetGameModeHash());
		if (mode == 0 || mode->m_extra != 0 || lastWeapon == -1 || weapon != lastWeapon)
		{
			if (((weapon != kWeapon_LateA && weapon != kWeapon_LateB) || racer.m_pRacerStats == 0 ||
				racer.m_pRacerStats->GetRacePercentage() < static_cast<double>(0.95f)) &&
				weapon != static_cast<int>(kCooldownWeapon))
			{
				ItemAllocTable* const tables = m_pTables[mode != 0 ? mode->m_tableIndex : 0];
				if (tables != 0)
				{
					ItemAllocTable& record = tables[tableIndex];
					float& lastAlloc = record.m_lastAllocTime[weapon];
					float elapsed = m_time;
					float cooldown;
					if (lastAlloc >= 0.0f)
					{
						elapsed -= lastAlloc;
						cooldown = record.m_cooldownTime[weapon];
					}
					else
					{
						cooldown = record.m_initialCooldown[weapon];
					}
					if (cooldown < elapsed)
					{
						if (record.m_active != 0)
						{
							const int maxCount = static_cast<int>(record.m_maxCount[weapon]);
							if (maxCount == -1)
							{
								found = 1;
							}
							else
							{
								const int active = GetNumActiveWeapons(weapon);
								if (active < maxCount)
								{
									const unsigned int left = maxCount - active;
									if (static_cast<int>(left) < static_cast<int>(count))
									{
										count = left;
									}
									found = 1;
								}
							}
						}
						if (found != 0)
						{
							lastAlloc = m_time;
						}
					}
				}
			}
		}
		if (found != 0)
		{
			break;
		}
	}
	return weapon;
}

// the racer's drive mode picks the record; the position band and the last weapon it removed steer the roll
int ItemAllocation::GetWeaponForPlayer(Racer* racer, unsigned int& count)
{
	if (m_loaded == 0 || racer == 0)
	{
		return kNoItem;
	}
	const unsigned int band = ItemAllocation_GetPositionBand(racer);
	count = 0;
	int lastWeapon = -1;
	const Inventory* const inventory = static_cast<const Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		lastWeapon = inventory->m_lastRemoved;
	}
	switch (racer->m_driveMode)
	{
	case eDriveMode_Car:
		return GetRandomItem(0, band, lastWeapon, *racer, count);
	case eDriveMode_Plane:
		return GetRandomItem(2, band, lastWeapon, *racer, count);
	case eDriveMode_Boat:
		return GetRandomItem(1, band, lastWeapon, *racer, count);
	}
	return -1;
}

// ascending chances (a bubble sort of the fifteen)
void ItemAllocation::SortRow(ItemAllocElement* row)
{
	for (int pass = 15; pass != 0; --pass)
	{
		for (int i = 0; i < 14; ++i)
		{
			if (row[i].m_chance > row[i + 1].m_chance)
			{
				const ItemAllocElement swap = row[i];
				row[i] = row[i + 1];
				row[i + 1] = swap;
			}
		}
	}
}

// what a cell name stands for: its weapon type (-1 for none) and value (0 for none)
int ItemAllocation::GetWeaponType(char* name, unsigned int& value)
{
	value = 0;
	for (unsigned int i = 0; i < 50; ++i)
	{
		if (_stricmp(g_ItemAllocation_weaponNames[i].m_name, name) == 0)
		{
			value = g_ItemAllocation_weaponNames[i].m_value;
			return g_ItemAllocation_weaponNames[i].m_weaponType;
		}
	}
	return -1;
}

// One record of a table from the sheet: eight columns of the bands (each weapon's weight, then sorted
// and made into running chances from 0 to 1) and the columns of each weapon's maximum in play, its
// cooldown and its initial cooldown.
void ItemAllocation::Initialise(ItemAllocTable& table, Worksheet* sheet, int record)
{
	char name[256];
	if (sheet->m_columnCount < 8)
	{
		return;
	}
	for (int band = 0; band < 8; ++band)
	{
		Column* const column = sheet->GetColumnByIndex(band);
		if (column != 0)
		{
			for (unsigned int i = 0; i < 15; ++i)
			{
				strcpy(name, g_ItemAllocation_columnNames[i]);
				strcat(name, g_ItemAllocation_recordSuffixes[record]);
				ItemAllocElement& element = table.m_elements[band][i];
				element.m_chance = static_cast<float>(column->GetInt(name, 0));
				unsigned int value;
				const int weaponType = GetWeaponType(name, value);
				element.m_weaponType = weaponType;
				element.m_value = value;
			}
		}
	}
	Column* column = sheet->GetColumnByIndex(8);
	memset(table.m_maxCount, -1, sizeof(table.m_maxCount));
	if (column != 0)
	{
		for (unsigned int i = 0; i < 15; ++i)
		{
			strcpy(name, g_ItemAllocation_columnNames[i]);
			strcat(name, g_ItemAllocation_recordSuffixes[record]);
			unsigned int value;
			const int weaponType = GetWeaponType(name, value);
			if (weaponType != -1)
			{
				table.m_maxCount[weaponType] = column->GetInt(name, 0);
			}
		}
	}
	column = sheet->GetColumnByIndex(9);
	for (unsigned int i = 0; i < 55; ++i)
	{
		table.m_lastAllocTime[i] = -1.0f;
	}
	memset(table.m_cooldownTime, 0, sizeof(table.m_cooldownTime));
	if (column != 0)
	{
		for (unsigned int i = 0; i < 15; ++i)
		{
			strcpy(name, g_ItemAllocation_columnNames[i]);
			strcat(name, g_ItemAllocation_recordSuffixes[record]);
			unsigned int value;
			const int weaponType = GetWeaponType(name, value);
			if (weaponType != -1)
			{
				table.m_cooldownTime[weaponType] = static_cast<float>(column->GetInt(name, 0));
			}
		}
	}
	column = sheet->GetColumnByIndex(10);
	memset(table.m_initialCooldown, 0, sizeof(table.m_initialCooldown));
	if (column != 0)
	{
		for (unsigned int i = 0; i < 15; ++i)
		{
			strcpy(name, g_ItemAllocation_columnNames[i]);
			strcat(name, g_ItemAllocation_recordSuffixes[record]);
			unsigned int value;
			const int weaponType = GetWeaponType(name, value);
			if (weaponType != -1)
			{
				table.m_initialCooldown[weaponType] = static_cast<float>(column->GetInt(name, 0));
			}
		}
	}
	for (int band = 0; band < 8; ++band)
	{
		ItemAllocElement* const row = table.m_elements[band];
		SortRow(row);
		const float zero = 0.0f;
		float total = zero;
		for (unsigned int i = 0; i < 15; ++i)
		{
			total += row[i].m_chance;
			row[i].m_chance = total;
		}
		for (unsigned int i = 0; i < 15; ++i)
		{
			row[i].m_chance = total > zero ? row[i].m_chance / total : zero;
		}
	}
}

// A mode entry and, the first time its sheet is seen, the sheet's table (a record each). Worksheets
// shared by modes share the table; returns whether a new table was made.
int ItemAllocation::ProcessWorksheet(Worksheet* sheet, unsigned int sheetHash, unsigned int modeHash, unsigned int allowSameTwice, unsigned int tableIndex, unsigned int modeIndex)
{
	unsigned int existing = kNumModes;
	for (unsigned int i = 0; i < kNumModes; ++i)
	{
		if (m_modes[i].m_sheetHash == sheetHash)
		{
			existing = m_modes[i].m_tableIndex;
			break;
		}
	}
	m_modes[modeIndex].m_modeHash = modeHash;
	m_modes[modeIndex].m_sheetHash = sheetHash;
	m_modes[modeIndex].m_tableIndex = existing;
	m_modes[modeIndex].m_extra = allowSameTwice;
	if (existing != kNumModes)
	{
		return 0;
	}
	m_modes[modeIndex].m_tableIndex = 0;
	if (sheet == 0)
	{
		return 0;
	}
	m_pTables[tableIndex] = new ItemAllocTable[m_numTables];
	memset(m_pTables[tableIndex], 0, m_numTables * sizeof(ItemAllocTable));
	for (unsigned int i = 0; i < m_numTables; ++i)
	{
		Initialise(m_pTables[tableIndex][i], sheet, i);
		m_pTables[tableIndex][i].m_pSheet = sheet->m_name;
		m_pTables[tableIndex][i].m_sheetHeader = sheet->m_nameHash;
		m_pTables[tableIndex][i].m_active = 1;
	}
	m_modes[modeIndex].m_tableIndex = tableIndex;
	return 1;
}

// The first update loads the tables: the modes of the "Modes" sheet, then the events' own sheets. After
// that the time runs while racing.
void ItemAllocation::Update()
{
	if (m_loaded != 0)
	{
		if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
		{
			m_time += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		return;
	}
	m_numTables = 3;
	unsigned int tableIndex = 0;
	if (GameDatabase::m_PodAllocationExcelData.m_worksheetCount == 0)
	{
		return;
	}
	SlDebugPrintfNoLevel("Loading weapon allocation spreadsheet\n");
	const int numEvents = static_cast<int>(GameDatabase::m_uNumWTEvents);
	Worksheet* const modes = GameDatabase::m_PodAllocationExcelData.GetWorksheet("Modes");
	if (modes == 0 || numEvents <= 0)
	{
		return;
	}
	const unsigned int numModes = modes->m_columnCount;
	for (unsigned int i = 0; i < numModes; ++i)
	{
		Column* const column = modes->GetColumnByIndex(i);
		const int mode = column->GetUint("GameMode", 0);
		const char* const sheetName = column->GetString("Sheet", "");
		Worksheet* const sheet = GameDatabase::m_PodAllocationExcelData.GetWorksheet(sheetName);
		const unsigned int allowSameTwice = column->GetUint("AllowSameWeaponTwiceInARow", 1) != 0;
		if (ProcessWorksheet(sheet, Hash(sheetName), mode, allowSameTwice, tableIndex, i) != 0)
		{
			++tableIndex;
		}
	}
	for (int i = 0; i < numEvents; ++i)
	{
		const WTEventInfo& info = GameDatabase::m_pWTEventsInfo[i];
		if (info.m_weaponAllocationSheet != 0)
		{
			Worksheet* const sheet = GameDatabase::m_PodAllocationExcelData.GetWorksheet(info.m_weaponAllocationSheet);
			if (ProcessWorksheet(sheet, Hash(info.m_weaponAllocationSheet), info.m_nameHash,
				info.m_allowSameWeaponTwiceInARow, tableIndex, numModes + i) != 0)
			{
				++tableIndex;
			}
		}
	}
	m_loaded = 1;
}
