#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"

class WeaponQueuedLaunch
{
public:
    float m_timer; // +0x0
    float m_interval; // +0x4
    WeaponLaunchProperties m_props; // +0x10
};
