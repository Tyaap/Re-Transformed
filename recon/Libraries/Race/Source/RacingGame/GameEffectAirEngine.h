#pragma once
#include "SeCore/Common/SePtr.h"
#include "GameEffectParticleSystem.h"

class SeInstanceNode;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectAirEngine : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectAirEngine(); // 0x008871F0
    virtual int Update(float) override; // 0x008864C0
    virtual void Destroy() override; // 0x00887080
    virtual void Start(float) override; // 0x00886C70
    virtual void Stop() override; // 0x00886CC0
    virtual void Attach(SeInstanceTransformNode*, SeInstanceTransformNode*, SlSimdMath::SlVector4*) override; // 0x00886C50
    virtual void OnInstance2(SeInstanceNode*, char*, char*, char*, unsigned int); // 0x00886D70

    void PrimaryEngineSetIntensity(float, float);  // 0x008862E0 [scored]
    void BoostEngineSetIntensity(float);  // 0x008863C0 [fp-callees]
    GameEffectAirEngine();  // 0x00886CF0 [file-fp]

    SePtr<SeInstanceParticleSystemNode > m_boostSystems[2]; // +0xE0
    float m_boostBlend; // +0xF0
    char m_unknownF4[0xC]; // up to the class size 0x100
};
