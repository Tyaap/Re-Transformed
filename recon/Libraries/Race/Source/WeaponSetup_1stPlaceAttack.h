#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponSetup1stPlaceAttackTypes.h"

class SlXMLAttribute;

class WeaponSetup_1stPlaceAttack
{
public:
    WeaponSetup_1stPlaceAttack();
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B3580
    // WeaponSetup_1stPlaceAttack();  // 0x008B42D0

    unsigned int m_renderDebug; // +0x0
    float m_timer; // +0x4
    float m_rearFireFollowOwnerTime; // +0x8
    WeaponSetup1stPlaceAttackSurface m_surfaces[3]; // +0xC
};
