#pragma once
// One row of the hit table in WeaponHitSetup (17 of them, 12 bytes each): the weapon's name, the XML key of both its
// values, and what its hit does. Guessed: the names.
#include "WeaponHitResult.h"

struct WeaponHitEntry
{
	const char* m_pName; // +0x0
	WeaponHitResult m_result; // +0x4
};
