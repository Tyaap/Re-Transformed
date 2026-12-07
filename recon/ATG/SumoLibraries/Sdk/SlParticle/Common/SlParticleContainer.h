#pragma once
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleContainerTypes.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
class SlParticleSpawnEventArray
{
public:
    SlParticleSpawnEventArray() : m_pData(0), m_unknown4(0), m_used(0), m_capacity(0), m_step(0x10) {}
    int Add_grow();  // 0x0061E440
    void SetData(SlParticleSpawnEvent* data);
    void Free();
    void Reserve(unsigned int count);

    SlParticleSpawnEvent * m_pData; // +0x0
    unsigned int m_unknown4; // +0x4
    unsigned int m_used; // +0x8
    unsigned int m_capacity; // +0xC
    unsigned int m_step; // +0x10
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SlInstanceParticleSystem;
class SlParticleStyle;
namespace SlSimdMath { class SlVector4; }

class SlParticleContainer
{
public:
    virtual ~SlParticleContainer();
    virtual void Init(SlInstanceParticleSystem*, SlParticleStyle*, unsigned int);
    void InitBuffers(unsigned int, unsigned int);  // 0x0061E240
    void ResetParticles();  // 0x0061E250
    void Update(float);  // 0x0061E270
    void AllocateBuffers();  // 0x0061E2A0
    void DeleteBuffers();  // 0x0061E350
    int Tick();  // 0x0061E3B0
    void Shutdown();  // 0x0061E510
    void ClearCaches();  // 0x0061E530
    SlParticleContainer();  // 0x0061E560
    void AddSpawnEvent(unsigned int, SlInstanceParticleEmitter*, const SlSimdMath::SlMatrix4&, const SlSimdMath::SlMatrix4&, float);  // 0x0061E680
    void AddAffectorTask(SlInstanceParticleAffector*);  // 0x0061E750
    int FindAndFixupSpawnEventEmitter();  // 0x0061E780
    // ~SlParticleContainer();  // 0x0061E7F0
    // Init(SlInstanceParticleSystem*, SlParticleStyle*, unsigned int);  // 0x0061E8A0
    // ~SlParticleContainer();  // 0x00624600

    SlSimdMath::SlVector4 m_dtSplat; // +0x10
    SeWeakPtr<SlInstanceParticleSystem > m_pSystem; // +0x20
    SeWeakPtr<SlParticleStyle > m_pStyle; // +0x28
    SeWeakPtr<SlInstanceParticleEmitter > m_pEmitter; // +0x30
    SePointerArray m_affectors; // +0x38
    SlParticleSpawnEventArray m_events; // +0x58
    char m_unknown6C[0x14];
    SlParticleContainerBuffer m_buffers[2]; // +0x80
    unsigned int m_ticks; // +0x140
    unsigned int m_streams; // +0x144
    float m_dt; // +0x148
    unsigned int m_updateFuncIndex; // +0x14C
    unsigned int m_spawned; // +0x150
    unsigned int m_unknown154; // +0x154
    unsigned int m_unknown158; // +0x158
    char m_unknown15C[0x4];
    unsigned int m_unknown160[4]; // +0x160
};

// Base class given by hand (docs/Overrides.csv).
class SlParticleContainer_Sprite : public SlParticleContainer
{
public:
    void Init(SlInstanceParticleSystem*, SlParticleStyle*, unsigned int);  // 0x006245B0
    SlParticleContainer_Sprite();  // 0x006245E0
};
