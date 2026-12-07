#pragma once
#include "DriveModeWeaponEffectSetupParams.h"

class SlXMLAttribute;

class WeaponEffectSetup
{
public:
    WeaponEffectSetup();  // 0x008A75E0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008D9290
    void Serialise();  // 0x008D9330
    void DestroyExposedVars();  // 0x008D9490

    DriveModeWeaponEffectSetupParams m_effects[10]; // +0x0
};
