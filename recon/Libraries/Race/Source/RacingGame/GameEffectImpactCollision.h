#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GameEffectParticleSystem.h"

class SeInstanceNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectImpactCollision : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectImpactCollision(); // 0x00885A00
    virtual void Init() override; // 0x008851F0
    virtual int Update(float) override; // 0x008853F0
    virtual void Start(float) override; // 0x00885210
    virtual void Stop() override; // 0x00885AD0
    virtual void OnInstance2(SeInstanceNode*, char*, unsigned int); // 0x00885250

    GameEffectImpactCollision();  // 0x00885220

    SlSimdMath::SlVector4 m_impactPosition; // +0xE0
    float m_impactTimer; // +0xF0
};
