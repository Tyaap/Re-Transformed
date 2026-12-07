#pragma once
// Types.h: include (WeaponLauncherManager::CreateLauncherType takes it by value)
// Hand-written. The kind of a weapon launcher: the values are CreateLauncherType's, each named after the launcher
// class it makes (guessed names; the type name is the original's).
enum LauncherTypes
{
	kLauncher_AllStarMove = 0,
	kLauncher_NonHomingRocket = 1,
	kLauncher_Rocket = 2,
	kLauncher_ArenaRocket = 3,
	kLauncher_Torpedo = 4,
	kLauncher_ArenaTorpedo = 5,
	kLauncher_ArenaNonHomingRocket = 6,
	kLauncher_Boost = 7,
	kLauncher_Shield = 8,
	kLauncher_Mine = 9,
	kLauncher_Blast = 10,
	kLauncher_Warp = 11,
	kLauncher_1stPlaceAttack = 12,
	kLauncher_WaterIceCannon = 13,
	kLauncher_AirIceCannon = 14,
	kLauncher_AllStarRocket = 15,
	kLauncher_AllStarMine = 16,
	kLauncher_AllStarBlast = 17,
	kLauncher_RCHomingMissile = 18,
	kLauncher_Flippy = 19,
	kLauncher_Time = 20,
	kLauncher_SuperGlove = 21,
	kLauncher_Firework = 22,
	kLauncher_MachineGun = 23,
	kLauncher_Pursuit = 24
};
