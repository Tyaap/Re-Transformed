#pragma once
// The strength of a weapon hit (WeaponObject::ApplyWeaponEffect / GetWeaponHitResult):
// WeaponHitSetup::GetWeaponHitSetup picks the "Ice_Level1-3" / "UF0_Level1-3" entry by it
// (WeaponEffect_IceCannon::GetWeaponHitLevel: the freeze count less one); the hot rod uses Level1 for "HotRod" and any
// other level for "HotRodSidePush". Other weapons ignore it. Guessed: the enumerator names.
enum WeaponHitLevel
{
	WeaponHitLevel_1 = 0,
	WeaponHitLevel_2 = 1,
	WeaponHitLevel_3 = 2,
};
