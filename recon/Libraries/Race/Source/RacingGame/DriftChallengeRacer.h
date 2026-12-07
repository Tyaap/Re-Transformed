#pragma once

class DriftChallengeRacer
{
public:
    int m_score; // +0x0
    float m_timeLeft; // +0x4
    char m_unknown8[0x4];
    float m_lastTimeLeft; // +0xC
    int m_zone; // +0x10
    float m_gateTime; // +0x14
    int m_zoneGates; // +0x18
    float m_gateTime2; // +0x1C
    float m_zoneTime; // +0x20
    char m_unknown24[0xC];
    float m_vector[4]; // +0x30
    int m_eliminated; // +0x40
    float m_eliminatedTime; // +0x44
    int m_finished; // +0x48
    float m_finishedTime; // +0x4C
    char m_unknown50[0x4];
    unsigned int m_lastLap; // +0x54
    float m_timeNotDrifting; // +0x58  Guessed: the name.
    unsigned char m_countersShown; // +0x5C
};
