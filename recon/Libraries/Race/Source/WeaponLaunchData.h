#pragma once

class SlXMLAttribute;

class WeaponLaunchData
{
public:
    WeaponLaunchData();
    void Serialise(SlXMLAttribute*, unsigned int, const char*, unsigned int);  // 0x008AE0F0

    float m_launchAngle; // +0x0
    float m_launchElevation; // +0x4
    float m_launchOffsetX; // +0x8
};
