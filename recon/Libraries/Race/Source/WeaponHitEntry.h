#pragma once
// Hand-written (docs/Overrides.csv: include;WeaponHitSetup;WeaponHitEntry.h): one row of the hit
// table in WeaponHitSetup (17 of them, 12 bytes each): the weapon's name, the XML key of both its
// values, and what its hit does. Known: the constructor (zeroes the results, then stores name,
// severity and coins per row) and GetWeaponHitSetup (returns the result's
// address). Guessed: the names. Not verified against the running game.
#include "WeaponHitResult.h"

struct WeaponHitEntry
{
	const char* m_pName;                // +0x0
	WeaponHitResult m_result;         // +0x4
};
