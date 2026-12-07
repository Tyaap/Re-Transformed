#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GameEffectParticleSystem.h"

class SeInstanceNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectSurfaceCollision : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectSurfaceCollision(); // 0x00886220
    virtual void Init() override; // 0x00885AC0
    virtual int Update(float) override; // 0x00885B10
    virtual void Start(float) override; // 0x00886030
    virtual void Stop() override; // 0x00885AD0
    virtual void OnInstance2(SeInstanceNode*, char*, unsigned int); // 0x00886060

    GameEffectSurfaceCollision();  // 0x00885AE0

    SlSimdMath::SlVector4 m_contactPosition; // +0xE0
};
