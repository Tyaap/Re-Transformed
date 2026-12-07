#pragma once

class BillyHatchetEventSetup
{
public:
    int m_timeLimit; // +0x0
    int m_targetScore; // +0x4
    int m_ballTopSpeed; // +0x8
    int m_ballGrowPerHit; // +0xC
    int m_reviveBonus; // +0x10
    float m_reviveTime; // +0x14
    float m_bananaRespawn; // +0x18
    int m_respawnPenalty; // +0x1C
    float m_warningDistanceSq; // +0x20
    float m_ballSizes[4]; // +0x24
};
