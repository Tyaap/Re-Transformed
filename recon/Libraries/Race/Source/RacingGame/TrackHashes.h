#pragma once
// Hand-written. Track name hashes (Track::m_nameHash; GetEventType also maps some).
// Each HASH_<name> = SumoHash("<name>"), the names being exe strings.
//
// Known: names, values. Assumed: enumerators (like the GenHashTable_* tables), the enum unnamed.
enum
{
	HASH_billyhatcher = 0xC5C9DEA1,
	HASH_burningrangers = 0x2DB91FC2,
	HASH_classic_b = 0xE87FDF22,
	HASH_goldenaxe = 0xDC93F18B,
	HASH_monkeyball = 0xE3121777,
	HASH_seasidehill2 = 0xD4257EBD,
	HASH_shinobi = 0x503C1CBC,
	HASH_skiesofarcadia = 0x7534B7CA,
	// from the game strings (exe, decrypted game data, pack TOCs)
	HASH_afterburner = 0xC72B3B98,
	HASH_outrun = 0x1EF56CE1,
};
