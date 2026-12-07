#pragma once
// Hand-written. The unlock hashes: the mod packs (FeGameDatabaseHelpers maps each to its Mod_<pack>.tga icon) and the licence
// texts (GameStateShowRewardEarned switches on the hash of the upgrade text).
// Each HASH_<name> = SumoHash("<name>"), the names being exe strings.
//
// Known: names, values. Assumed: enumerators (like the GenHashTable_* tables), the enum unnamed.
enum
{
	HASH_GenesisPackMod = 0xB5D1B3F7,
	HASH_AllStarsPackMod = 0x197D28B5,
	HASH_SaturnPackMod = 0x60FF60A2,
	HASH_DreamcastPackMod = 0xA655C4F9,
	HASH_ArcadePackMod = 0xBD58EE44,
	HASH_AgesPackMod = 0xF4D657CF,
	HASH_LICENCE_BRONZE = 0x97F59BE8,
	HASH_LICENCE_SILVER = 0xE28AA5CE,
	HASH_LICENCE_GOLD = 0xDFAC4943,
	HASH_LICENCE_ALLSTAR = 0xEBB4229A,
	HASH_LICENCE_SUPER_ALLSTAR = 0xD9824660,
};
