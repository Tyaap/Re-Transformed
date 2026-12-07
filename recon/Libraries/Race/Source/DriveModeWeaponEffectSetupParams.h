#pragma once
// Hand-written. One weapon effect's parameters per vehicle type; WeaponEffectSetup holds ten of them and
// each WeaponEffect_Base points at its own (m_pSetup). The constructor and Serialise are
// WeaponEffectSetup::WeaponEffectSetup and WeaponEffectSetup::Serialise.
#include "WeaponEffectSetupParams.h"

class SlXMLAttribute;

class DriveModeWeaponEffectSetupParams
{
public:
	void Serialise(SlXMLAttribute* attribute, unsigned int flags);

	WeaponEffectSetupParams m_car;        // +0x0  drive mode 0
	WeaponEffectSetupParams m_boat;       // +0x20 drive mode 2
	WeaponEffectSetupParams m_plane;      // +0x40 drive mode 1
	WeaponEffectSetupParams m_unknown60; // +0x60 constructed, never serialised or read
};
