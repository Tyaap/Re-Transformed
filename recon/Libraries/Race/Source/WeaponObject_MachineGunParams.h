#pragma once
// Hand-written. WeaponObject_MachineGun's nested tuning block (no generated definition): one static
// instance, serialised by WeaponSetupManager::Serialise as
// "Air_MachineGun". Member names are the attribute names it registers.
#include "Libraries/Race/Source/RacingGame/WeaponObject_MachineGun.h"

class SlXMLAttribute;

class WeaponObject_MachineGun::Params
{
public:
	void Serialise(SlXMLAttribute* parent, unsigned int flags);   // 0x006F7240
	void OnChangeParams();                                          // 0x006F7860 (the tuning changed)

	float m_fFireRate;          // +0x0
	float m_fFireSpeed;         // +0x4
	float m_fFireDistance;      // +0x8
	float m_fPlaneAngVelMul;    // +0xC
	float m_fXGunOffset;        // +0x10
	float m_fYGunOffset;        // +0x14
	float m_fZGunOffset;        // +0x18
	float m_fRandomOffset;      // +0x1C
};
