#pragma once

class WeaponSetup
{
public:
    virtual ~WeaponSetup() {} // 0x006CC500
};

class SlXMLAttribute;

class WeaponSetup_Boost
{
public:
    WeaponSetup_Boost();  // 0x008B3510
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x008B3520

    float m_multiShotDelay; // +0x0
};

class WeaponSetup_Shield
{
public:
    WeaponSetup_Shield();
    // WeaponSetup_Shield();  // 0x008B3270
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B32C0

    float m_time; // +0x0
    int m_numShields; // +0x4
    float m_minShieldTime; // +0x8
    float m_modelScaleLand; // +0xC
    float m_modelScaleSea; // +0x10
    float m_modelScaleAir; // +0x14
    float m_minScale; // +0x18
    float m_minDist; // +0x1C
    float m_maxScale; // +0x20
    float m_maxDist; // +0x24
    float m_nearlyOffTimeRemaining; // +0x28
    float m_offTimeRemaining; // +0x2C
};
