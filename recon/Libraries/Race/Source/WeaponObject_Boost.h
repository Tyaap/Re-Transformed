#pragma once

class WeaponObject;
class WeaponSetup_Boost;

class WeaponObject_Boost
{
public:
    WeaponObject_Boost();  // 0x007E9760
    void StartBoost();  // 0x007E9790 [callgraph2]
    void StopBoost();  // 0x007E9820 [fp-callees]
    void Init_Boost(int, int);  // 0x007E98A0 [file-fp]
    void Update(float);  // 0x007E98F0 [file-fp]
    void Destroy();  // 0x007E9940

    float m_unknown0; // +0x0
    WeaponObject * m_pWeaponObject; // +0x4
    int m_boostsRemaining; // +0x8
    float m_timer; // +0xC
    int m_isBoosting; // +0x10
    const WeaponSetup_Boost * m_pSetup; // +0x14
};
