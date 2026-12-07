#pragma once
#include "WeaponHitEntry.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class SlXMLAttribute;
class SlowdownSeverity;

class WeaponHitSetup
{
public:
    const WeaponHitResult* GetWeaponHitSetup(WeaponType, unsigned int) const;  // 0x007F3E30
    WeaponHitSetup();  // 0x007F3FB0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007F4130
    void GetWeaponHitSetup(WeaponType, unsigned int, SlowdownSeverity&, unsigned int&) const;  // 0x007F41F0

    WeaponHitEntry m_entries[17]; // +0x0
};
