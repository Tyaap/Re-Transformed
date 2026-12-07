#pragma once
#include "SeCore/Common/SePtr.h"

class SeNodeBase;

class DopplerSound
{
public:
    void Reset();
    DopplerSound(const DopplerSound&);  // 0x0080D740
    DopplerSound(SePtr<SeNodeBase >);  // 0x0080D7E0
    ~DopplerSound();  // 0x0080D8B0

    SePtr<SeNodeBase > m_node; // +0x0
    float m_current; // +0x8
    float m_target; // +0xC
    float m_prevDistanceSq; // +0x10
    float m_distanceSq; // +0x14
    float m_lastRtpc; // +0x18
};
