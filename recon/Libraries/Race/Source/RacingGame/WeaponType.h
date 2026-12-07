#pragma once
// Types.h: include
// Hand-written. The weapon types: the enumerator names are the game's own, from its name table
// (s_WeaponTypeNames below: the names are indexed by the value, including
// the original's spellings "KWPN_..." and "VARIENTS"). Replaces Types.h's opaque WeaponType.
// The weapon setups' XML names by the same value: WeaponSetupManager g_WeaponSetupTypeNames.

enum WeaponType
{
	kWPN_ROCKET = 0,
	kWPN_ROCKET_ALT = 1,
	kWPN_ARENA_ROCKET = 2,
	kWPN_1ST_PLACE_ATTACK_PROJECTILE = 3,
	kWPN_TORPEDO = 4,
	kWPN_TORPEDO_ALT = 5,
	kWPN_ARENA_TORPEDO = 6,
	kWPN_AIR_MACHINEGUN = 7,
	kWPN_AIR_HOMINGBOLT = 8,
	kWPN_NON_HOMING_ROCKET = 9,
	kWPN_NON_HOMING_ROCKET_ALT = 10,
	kWPN_ARENA_NON_HOMING_ROCKET = 11,
	kWPN_WATER_ICE_CANNON = 12,
	kWPN_WATER_ICE_CANNON_ALT = 13,
	kWPN_AIR_ICE_CANNON = 14,
	kWPN_ENEMY_LASER = 15,
	kWPN_ROCKET_ALLSTAR = 16,
	kWPN_FLIPPY = 17,
	kWPN_FLIPPY_ALT = 18,
	kWPN_AIR_ICE_CANNON_ALT = 19,
	KWPN_MAX_ROCKET_VARIENTS = 20,
	kWPN_ALLSTAR = 21,
	kWPN_BOOST = 22,
	kWPN_SHIELD = 23,
	kWPN_MINE = 24,
	kWPN_MINE_ALLSTAR = 25,
	kWPN_FIREWORK = 26,
	kWPN_WATER_WAVEPUSH = 27,
	kWPN_STARPOWERBOOST = 28,
	kWPN_SHOWBOAT = 29,
	kWPN_BLAST = 30,
	kWPN_BLAST_ALLSTAR = 31,
	kWPN_WARP = 32,
	kWPN_CHARGELASER = 33,
	KWPN_1ST_PLACE_ATTACK = 34,
	kWPN_NON_HOMING_STICKY = 35,
	KWPN_RC_HOMING_MISSILE = 36,
	kWPN_TIME = 37,
	kWPN_SUPER_GLOVE = 38,
	kWPN_PURSUIT = 39,
	kWPN_MAX_TYPES = 40,
	kWPN_EXPLOSION_BOMB = 41,
	kWPN_EXPLOSION_ROCKET = 42,
	kWPN_EXPLOSION_NON_HOMING_ROCKET = 43,
	kWPN_EXPLOSION_PUFFERFISH = 44,
	kWPN_EXPLOSION_ALL_STAR_ROCKET = 45,
	kWPN_EXPLOSION_ALL_STAR_MINE = 46,
	WeaponType_ForceInt = 0x7FFFFFFF
};

// The name tables: statics in this header, so each file that includes it has its own copy (the PC
// original: 477 weapon-type tables, each next to its WeaponFx.h hash copies; WeaponPodManager's files have
// the tables without them). Other files have their own named copies (WeaponManager g_WeaponTypeNames,
// GameDatabase g_WeaponAudioTypeNames and g_AllStarWeaponAudioEvents, WeaponSetupManager
// g_WeaponSetupTypeNames, SeAudio_Wwise_Attributes g_SeAudio_TriggerTypeNames). Guessed: the array names.

// the weapon types by WeaponType (the network and debug names)
static const char* s_WeaponTypeNames[47] =
{
	"kWPN_ROCKET", "kWPN_ROCKET_ALT", "kWPN_ARENA_ROCKET", "kWPN_1ST_PLACE_ATTACK_PROJECTILE", "kWPN_TORPEDO",
	"kWPN_TORPEDO_ALT", "kWPN_ARENA_TORPEDO", "kWPN_AIR_MACHINEGUN", "kWPN_AIR_HOMINGBOLT", "kWPN_NON_HOMING_ROCKET",
	"kWPN_NON_HOMING_ROCKET_ALT", "kWPN_ARENA_NON_HOMING_ROCKET", "kWPN_WATER_ICE_CANNON", "kWPN_WATER_ICE_CANNON_ALT",
	"kWPN_AIR_ICE_CANNON", "kWPN_ENEMY_LASER", "kWPN_ROCKET_ALLSTAR", "kWPN_FLIPPY", "kWPN_FLIPPY_ALT",
	"kWPN_AIR_ICE_CANNON_ALT", "KWPN_MAX_ROCKET_VARIENTS", "kWPN_ALLSTAR", "kWPN_BOOST", "kWPN_SHIELD",
	"kWPN_MINE", "kWPN_MINE_ALLSTAR", "kWPN_FIREWORK", "kWPN_WATER_WAVEPUSH", "kWPN_STARPOWERBOOST",
	"kWPN_SHOWBOAT", "kWPN_BLAST", "kWPN_BLAST_ALLSTAR", "kWPN_WARP", "kWPN_CHARGELASER", "KWPN_1ST_PLACE_ATTACK",
	"kWPN_NON_HOMING_STICKY", "KWPN_RC_HOMING_MISSILE", "kWPN_TIME", "kWPN_SUPER_GLOVE", "kWPN_PURSUIT",
	"kWPN_MAX_TYPES", "kWPN_EXPLOSION_BOMB", "kWPN_EXPLOSION_ROCKET", "kWPN_EXPLOSION_NON_HOMING_ROCKET",
	"kWPN_EXPLOSION_PUFFERFISH", "kWPN_EXPLOSION_ALL_STAR_ROCKET", "kWPN_EXPLOSION_ALL_STAR_MINE"
};

// the weapon setups' names by WeaponType (the database columns; "" for none)
static const char* s_WeaponSetupNames[47] =
{
	"Rocket", "RocketAlt", "ArenaRocket", "FirstPlaceAttackProjectile", "Torpedo", "TorpedoAlt",
	"ArenaTorpedo", "MachineGun", "AirHomingBolt", "IceCannon", "IceCannonAlt", "ArenaNonHomingRocket",
	"WaterIceCannon", "WaterIceCannonAlt", "AirIceCannon", "EnemyLaser", "AllStarEggmanRocket", "Flippy",
	"Flippy_Alt", "AirIceCannonAlt", "", "AllStar", "Boost", "Shield", "Mine", "AllStarMine", "Firework",
	"WaterWavePush", "StarPowerBoost", "ShowBoat", "Blast", "AllStarBlast", "Warp", "ChargeLaser",
	"FirstPlaceAttack", "NonHomingSticky", "RCHomingMissile", "Time", "SuperGlove", "Pursuit", "",
	"Bomb_Explosion", "Rocket_Explosion", "Non_Homing_Rocket_Explosion", "Mine_Explosion", "AllStarRocketExplosion",
	"AllStarMineExplosion"
};

// the weapon audio events
static const char* s_WeaponAudioEventNames[22] =
{
	"kPlay_Appear", "kStop_Appear", "kPlay_ActiveLoop", "kStop_ActiveLoop", "kPlay_FadeAway", "kStop_FadeAway",
	"kPlay_PerformAction", "kStop_PerformAction", "kPlay_Extra_1", "kStop_Extra_1", "kPlay_Extra_2",
	"kStop_Extra_2", "kPlay_Extra_3", "kStop_Extra_3", "kPlay_Extra_4", "kStop_Extra_4", "kPlay_WiiUWC_1",
	"kStop_WiiUWC_1", "kPlay_WiiUWC_2", "kStop_WiiUWC_2", "kAudioEvent_None", "kSomeGameSpecificEvent"
};

// the audio trigger types
static const char* s_AudioTriggerTypeNames[4] =
{
	"kTriggerType_None", "kTriggerType_PlayOnStartUp", "kTriggerType_GameEventTrigger", "kTriggerType_CollisionTrigger"
};
