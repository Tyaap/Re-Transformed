#pragma once

class SlXMLAttribute;

class WeaponHitResult
{
public:
    // m_slowdownSeverity: the SlowdownSeverity one up (the getters subtract 1; 0 = none). Guessed: the names.
    enum
    {
        kSlowdown_None = 0,
        kSlowdown_Light = 1,
        kSlowdown_Medium = 2,
        kSlowdown_Heavy = 3
    };

    WeaponHitResult() : m_slowdownSeverity(kSlowdown_None), m_numCoinsToDrop(0) {}
    void SerialiseSlowdownSeverity(SlXMLAttribute*, const char*, unsigned int);  // 0x007F3F60 [callgraph2]
    void SerialiseNumCoinsToDrop(SlXMLAttribute*, const char*, unsigned int);  // 0x007F3F80 [callgraph2]

    int m_slowdownSeverity; // +0x0
    unsigned int m_numCoinsToDrop; // +0x4
};
