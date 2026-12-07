#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameEffect.h"

class RacerInfo;
class SeInstanceAnimationStreamNode;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectTransform : public GameEffect
{
public:
    virtual ~GameEffectTransform(); // 0x00883DF0
    virtual void Init() override; // 0x008836D0
    virtual int Update(float) override; // 0x00883370
    virtual void Destroy() override; // 0x00882F80
    virtual void Start(float) override; // 0x00697CA0
    virtual void Stop() override; // 0x0075B850
    virtual void Render(unsigned int); // 0x0068CB30

    void TriggerTransformEffect(int);  // 0x008831E0
    GameEffectTransform(RacerInfo*);  // 0x00883560 [file-fp]
    // ~GameEffectTransform();  // 0x00883620

    char m_unknown54[0xC];
    RacerInfo * m_pRacerInfo; // +0x60
    SePtr<SeInstanceTransformNode > m_pModel; // +0x64
    SePtr<SeInstanceAnimationStreamNode > m_animated[8]; // +0x6C
    SePtr<SeInstanceParticleSystemNode > m_particles[3]; // +0xAC
    SePtr<SeInstanceTransformNode > m_locators[4]; // +0xC4
    int m_vehicle; // +0xE4
    SlSimdMath::SlVector4 m_position; // +0xF0
};
