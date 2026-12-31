#pragma once
#include "WeaponSetup_Explosion.h"

class SlXMLAttribute;

class WeaponSetup_ExplosionGroup
{
public:
	void Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags);  // 0x008B1140

	WeaponSetup_Explosion m_land; // +0x0
	WeaponSetup_Explosion m_water; // +0x24
	WeaponSetup_Explosion m_air; // +0x48
};
