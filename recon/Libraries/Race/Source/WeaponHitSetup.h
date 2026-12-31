#pragma once
#include "WeaponHitType.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class SlXMLAttribute;
class SlowdownSeverity;

class WeaponHitSetup
{
public:
	const WeaponHitResult* GetWeaponHitSetup(WeaponType type, unsigned int level) const;  // 0x007F3E30
	WeaponHitSetup();  // 0x007F3FB0
	void Serialise(SlXMLAttribute* parent, unsigned int flags);  // 0x007F4130
	void GetWeaponHitSetup(WeaponType type, unsigned int level, SlowdownSeverity& severity, unsigned int& coins) const;  // 0x007F41F0

	WeaponHitType m_entries[17]; // +0x0
};
