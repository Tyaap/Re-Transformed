#pragma once

class SlXMLAttribute;

class WeaponEffectSetupParams
{
public:
    WeaponEffectSetupParams();  // 0x008D8FC0
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008D9000

    float m_totalDuration; // +0x0
    float m_playerDurationModifier; // +0x4
    float m_animatedEffectDuration; // +0x8
    float m_accnUp; // +0xC
    float m_accnAway; // +0x10
    float m_accnAwayComOffsetZ; // +0x14
    unsigned int m_applyPhysicsForce; // +0x18
    float m_strengthIncCooldown; // +0x1C
};
