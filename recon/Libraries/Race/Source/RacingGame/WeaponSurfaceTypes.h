#pragma once
// Hand-written. The surface a weapon setup is chosen for (WeaponSetupManager::GetMineSetup /
// GetBlastSetup / GetExplosionSetup: each setup group holds a land, a water and an air block,
// debug-named "Mine_Land" / "Mine_Water" / "Mine_Air"). WeaponHelpers::GetSurfaceTypeFromDriveMode
// gives car 0, plane 1, boat 2 and 3 for a racer without a drive mode; the setup groups
// take anything but 1 and 2 as land.
// Known: the values and the blocks they pick. Assumed: the names.
enum WeaponSurfaceTypes
{
	WeaponSurfaceTypes_Land = 0,
	WeaponSurfaceTypes_Air = 1,
	WeaponSurfaceTypes_Water = 2,
	WeaponSurfaceTypes_None = 3,
};
