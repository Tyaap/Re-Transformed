#pragma once

class Racer;

class BoostStart
{
public:
    // m_autoMask: what the automatic revs do in window i (0..2). Guessed: the names.
    enum
    {
        kAuto_PassedStage0 = 0x01, // bit i: rev once the window's trigger time has passed (a failed rev)
        kAuto_PassedStage1 = 0x02,
        kAuto_PassedStage2 = 0x04,
        kAuto_HitStage0 = 0x08, // bit 3 + i: rev inside the window, m_autoSlack wider than the threshold
        kAuto_HitStage1 = 0x10,
        kAuto_HitStage2 = 0x20,
        kAuto_StopAfterHit = 0x40, // stop the automatic revs after the first hit
        kAuto_Local = 0x80, // set by the ability path: hits are not sent to Racer +0xD7DC / the network
        kAuto_PassAll = kAuto_PassedStage0 | kAuto_PassedStage1 | kAuto_PassedStage2,
        kAuto_Ability = kAuto_PassAll | kAuto_Local
    };

    ~BoostStart();  // 0x0075B850 (folded empty body; deleted by the rolling start / grid behaviours)
    void OnRevEngine();  // 0x008C2910
    void OnExit();  // 0x008C2A70
    void Update();  // 0x008C2B60 [callgraph3]
    void DetermineAutoBoost();  // 0x008C2DB0
    BoostStart(Racer*);  // 0x008C30D0

    Racer * m_pRacer; // +0x0
    int m_bRevHeld; // +0x4
    int m_stageHit[3]; // +0x8
    int m_numHits; // +0x14
    int m_boostLevel; // +0x18
    int m_numFails; // +0x1C
    unsigned int m_bAutoBoost; // +0x20
    unsigned int m_autoMask; // +0x24
    float m_autoSlack; // +0x28
    float m_boostDuration; // +0x2C
    float m_unknown30; // +0x30
};
