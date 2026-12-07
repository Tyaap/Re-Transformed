#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponSinMovement.h"

class SlXMLAttribute;

class WeaponObjectSetup
{
public:
    WeaponObjectSetup();  // 0x007F4220
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007F4250

    Weapons::SinMovementSetup m_sinUp; // +0x0
    Weapons::SinMovementSetup m_sinRight; // +0x24
    float m_driftLaunchAngle; // +0x48
    unsigned int m_renderDebug; // +0x4C
    unsigned int m_collideWithTrackEdges; // +0x50
};
