#pragma once
// The RC homing missile setup variants. WeaponSetupManager::GetRCHomingMissileSetup indexes m_rcHomingMissiles;
// SerialiseRCHomingMissileVariants reads them from the XML groups "RCHomingMissile", "RCHomingMissile_Rear",
// "RCHomingMissle_Arena", "RCHomingMissle_Arena_Rear".
//
// Guessed: the names.
enum RCHomingVarients
{
	RCHomingVarients_Normal = 0,
	RCHomingVarients_Rear = 1,
	RCHomingVarients_Arena = 2,
	RCHomingVarients_ArenaRear = 3,
};
