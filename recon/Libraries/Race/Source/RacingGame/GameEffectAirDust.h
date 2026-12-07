#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GameEffectParticleSystem.h"

namespace SlSimdMath { class SlVector4; }

class GameEffectAirDust : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectAirDust(); // 0x00885140
    virtual int Update(float) override; // 0x008850D0
    virtual void Destroy() override; // 0x008850A0
    virtual void Start(float) override; // 0x00885210
    virtual void Stop() override; // 0x00885AD0

    GameEffectAirDust();  // 0x00884DF0
    void UpdateMatrix();  // 0x00884E30

    SlSimdMath::SlVector4 m_lastForward; // +0xE0
    unsigned int m_unknownF0; // +0xF0
};
