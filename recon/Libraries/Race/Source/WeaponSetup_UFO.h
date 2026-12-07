#pragma once
// Hand-written: the setups of the UFO weapon, one each for land, air and sea (the object picks one by
// its surface). The name of the class is the console build's (WeaponSetup_UFO::WeaponSetup_UFO).
#include "WeaponSetup_UFOSurface.h"

class WeaponSetup_UFO
{
public:
	WeaponSetup_UFO();  // 0x007E99E0

	WeaponSetup_UFOSurface m_land;   // +0x00
	WeaponSetup_UFOSurface m_water;  // +0x60
	WeaponSetup_UFOSurface m_air;    // +0xC0
};
