#pragma once

class Racer;

class EngineKillSwitch
{
public:
    ~EngineKillSwitch();  // 0x0075B850 (folded with the other empty functions)
    void Reset();  // 0x0080C9F0
    EngineKillSwitch();  // 0x0080CA10
    void Update(float);  // 0x0080CA30

    int m_active; // +0x0
    Racer * m_pRacer; // +0x4
    float m_volume; // +0x8
    int m_killed; // +0xC
};
