#pragma once
#include "WeaponLaunchData.h"

class SlXMLAttribute;

class WeaponLaunchSetupData
{
public:
    void GetLaunchData(int, int, unsigned int, float*, float*, float*) const;  // 0x008AE070
    void Serialise(SlXMLAttribute*, unsigned int, const char*);  // 0x008AE280 [callgraph2]

    WeaponLaunchData m_launchData[3]; // +0x0
};
