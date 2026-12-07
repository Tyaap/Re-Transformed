#pragma once
// Hand-written. The RC homing missile setup variants (WeaponSetupManager::GetRCHomingMissileSetup
// 0x007F2AA0 indexes m_rcHomingMissiles; SerialiseRCHomingMissileVariants 0x007F2C40 reads them from the
// XML groups "RCHomingMissile", "RCHomingMissile_Rear", "RCHomingMissle_Arena", "RCHomingMissle_Arena_Rear").
//
// Known: the values and their XML groups. Assumed: the names.
enum RCHomingVarients
{
	RCHomingVarients_Normal = 0,
	RCHomingVarients_Rear = 1,
	RCHomingVarients_Arena = 2,
	RCHomingVarients_ArenaRear = 3,
};
