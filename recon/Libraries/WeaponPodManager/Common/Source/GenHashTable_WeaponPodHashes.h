#pragma once
// The weapon pod kinds, the pickup scoring messages and the game names the pods test: each HASH_<name> =
// SumoHash("<name>"), the names being exe strings.
// The names Race uses too are defined again in Race's GenHashTable_GameHashes.h.
//
// Guessed: the file name, enumerators (like the GenHashTable_* tables), the enum unnamed.
enum : unsigned int
{
	HASH_BattleRace = 0xE64B5DD8,
	HASH_Score_AllStarMedal = 0xFA419933,
	HASH_Score_SuperPickup = 0x99615CEE,
	HASH_Score_WeaponPickup = 0x0DF66601,
	HASH_WeaponPod_AirIceCannon = 0x520F93AA,
	HASH_WeaponPod_AirMine = 0x877B8372,
	HASH_WeaponPod_AllStar = 0xB1050A4D,
	HASH_WeaponPod_AllStarMedal = 0x54D8412F,
	HASH_WeaponPod_ArenaNonHomingRocket = 0x8BDD899B,
	HASH_WeaponPod_ArenaRocket = 0x9A42D201,
	HASH_WeaponPod_ArenaTorpedo = 0x10E897B9,
	HASH_WeaponPod_Attack = 0x0B03676A,
	HASH_WeaponPod_Blast = 0x4ED09E89,
	HASH_WeaponPod_Boost = 0x26B9746A,
	HASH_WeaponPod_ChargeLaser = 0x7976072B,
	HASH_WeaponPod_DefaultRandom = 0xD85CDC48,
	HASH_WeaponPod_Defence = 0xB71C988B,
	HASH_WeaponPod_Empty = 0x10ACFFAB,
	HASH_WeaponPod_Firework = 0x09D7DE07,
	HASH_WeaponPod_FirstPlaceAttack = 0x5205B04B,
	HASH_WeaponPod_Flippy = 0x2405E1CA,
	HASH_WeaponPod_HomingBolt = 0x495C8DEF,
	HASH_WeaponPod_MachineGun = 0xC6443B9E,
	HASH_WeaponPod_Mine = 0x9B7B597A,
	HASH_WeaponPod_NonHomingRocket = 0x9004E1D9,
	HASH_WeaponPod_Pursuit = 0xA4335CA9,
	HASH_WeaponPod_Rocket = 0xB013AC72,
	HASH_WeaponPod_Shield = 0x4A7409DD,
	HASH_WeaponPod_ShowBoat = 0xF936B1C6,
	HASH_WeaponPod_SuperGlove = 0x8318C494,
	HASH_WeaponPod_Time = 0x6012F6BA,
	HASH_WeaponPod_Torpedo = 0x024A6DA1,
	HASH_WeaponPod_Warp = 0x9EF371D7,
	HASH_WeaponPod_WaterBoost = 0x3543C55F,
	HASH_WeaponPod_WaterIceCannon = 0xBFB9A731,
	HASH_WeaponPod_WaterMine = 0xD8CA2E76,
	HASH_WeaponPod_WavePush = 0x90634FFE,

	// Pod kinds whose names are not found, given descriptive names from what they give. These names do NOT hash to the
	// values: replace an entry with a HASH_ enumerator when its real name is found.
	//
	// Guessed: enumerators.
	DESC_WeaponPod_RCVehicle = 0x63E899BF      // the RC homing missile (RCVehicle_Land / RCVehicle_Water rows)
};

// The racer service ids the pods ask for (Race's GenHashTable_ServiceHashes).
//
// Guessed: enumerators, the enum unnamed.
enum : unsigned int
{
	ServiceHash_ALLSTARCOINMAGNET = 0x36CBC612,  // AllStarCoinMagnet
	ServiceHash_ALLSTARPOWER = 0xB2561018,  // AllStar::RacerAllStarPower
	ServiceHash_INVENTORY = 0x936BFD9D,  // Inventory
	ServiceHash_WEAPONPODMAGNET = 0x0DA7131D    // WeaponPodMagnet
};
