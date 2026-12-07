#pragma once
// Hand-written. Racer (character) name hashes: RacerInfo::m_hash of the named racer.
// Each HASH_<name> = SumoHash("<name>"), the names being exe strings.
//
// Known: names, values. Assumed: enumerators (like the GenHashTable_* tables), the enum unnamed.
enum
{
	HASH_avatar = 0x0168AFAB,
	HASH_beat = 0x3EB380E1,
	HASH_eggman = 0x4BC68247,
	HASH_meemee = 0x3EDA2A7F,
	HASH_metalsonic = 0x67E35181,
	HASH_reala = 0x567C39EF,
	HASH_segabot = 0x50EDB396,
	HASH_shadow = 0x71992994,
	HASH_shogun = 0x76A5F3A9,
	HASH_sonic = 0x4D046A03,
	HASH_wreckitralph = 0x645BE891,
	// from the game strings (exe, decrypted game data, pack TOCs)
	HASH_amy = 0x6056DF71,
	HASH_gum = 0x75606460,
	HASH_nights = 0x38A394ED,
	HASH_vyse = 0x98FD3FEC,
	// from the game strings, the racers of the Billy Hatchet capture shouts
	HASH_aiai = 0x958293EA,
	HASH_alexkidd = 0xC61B5EC5,
	HASH_amigo = 0x8AD79797,
	HASH_bdjoe = 0xD4CB648B,
	HASH_danicapatrick = 0xB43366C0,
	HASH_footballmanager = 0xEFC8155C,
	HASH_gilius = 0xBB45360B,
	HASH_joemusashi = 0xCC978629,
	HASH_knuckles = 0xCD745831,
	HASH_mii = 0xD7BC0C4A,
	HASH_pudding = 0xBD9083B1,
	HASH_tails = 0xAADF30CD,
	HASH_teamfortress = 0xB1870B83,
	HASH_ulala = 0x9CDF9864,
};
