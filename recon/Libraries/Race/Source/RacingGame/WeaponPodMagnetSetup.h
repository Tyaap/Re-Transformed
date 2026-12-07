#pragma once

class SlXMLAttribute;

class WeaponPodMagnetSetup
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/WeaponPodMagnetSetup_VehicleParams.inl):
    // Hand-written (docs/Overrides.csv: nested), pasted into WeaponPodMagnetSetup's body by the generator.
    // WeaponPodMagnetSetup::VehicleParams (0x10 bytes): the magnet's cone for one drive mode.
    class VehicleParams
    {
    public:
    	void Serialise(SlXMLAttribute*, unsigned int, const char*);  // 0x006E5EA0

    	unsigned int m_enabled;    // +0x0
    	float m_coneAngle;         // +0x4
    	float m_coneHeight;        // +0x8
    	float m_coneOffset;        // +0xC
    };

    void Serialise(SlXMLAttribute*, unsigned int, const char*);  // 0x006E6580

    WeaponPodMagnetSetup::VehicleParams m_vehicles[3]; // +0x0
    unsigned int m_renderDebug; // +0x30
    unsigned int m_renderDebugCone; // +0x34
    float m_speedScale; // +0x38
    float m_accelExpLat; // +0x3C
    float m_accelExpLong; // +0x40
    float m_attractTimeLat0; // +0x44
    float m_attractTimeLat1; // +0x48
    float m_attractTimeLong0; // +0x4C
    float m_attractTimeLong1; // +0x50
    float m_unknown54[3]; // +0x54
    float m_resetTime; // +0x60
};

extern WeaponPodMagnetSetup g_WeaponPodMagnetSetup_WeaponPods;    // WeaponPodMagnet.cpp
extern WeaponPodMagnetSetup g_WeaponPodMagnetSetup_AllStarCoins;  // WeaponPodMagnet.cpp
