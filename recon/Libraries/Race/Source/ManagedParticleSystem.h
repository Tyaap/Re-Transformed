#pragma once
#include "SeCore/Common/SePtr.h"

class Racer;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class ManagedParticleSystem
{
public:
    ManagedParticleSystem();  // 0x007584B0
    void Shutdown();  // 0x007584D0
    void Trigger(unsigned int);  // 0x00758660
    void Initialise(Racer*, unsigned int, float, float, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SeInstanceTransformNode*);  // 0x00758780
    void Update(float);  // 0x007589D0

    SePtr<SeInstanceParticleSystemNode > m_pSystem; // +0x0
    Racer * m_pRacer; // +0x8
    SeInstanceTransformNode * m_pEntity; // +0xC
    float m_duration; // +0x10
    float m_fadeTime; // +0x14
    float m_timeLeft; // +0x18
};

class ParticleSystemHelpers
{
public:
    static void SetActive(SePtr<SeInstanceParticleSystemNode >, unsigned int);  // 0x007584F0 [callgraph3]
    static void Trigger(SePtr<SeInstanceParticleSystemNode >);  // 0x00758560 [callgraph2]
};
