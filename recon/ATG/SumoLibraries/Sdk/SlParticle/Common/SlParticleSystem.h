#pragma once
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"

class SlDefinitionParticleAffector;
class SlInstanceParticleSystem;

class SlDefinitionParticleSystem
{
public:
    void RemoveAffector(SlDefinitionParticleAffector*);  // 0x00518EA0
    void RemoveInstance(SlInstanceParticleSystem*);  // 0x00526110
    SlDefinitionParticleSystem();  // 0x0061CB70
    ~SlDefinitionParticleSystem();  // 0x0061CBC0
    void Init();  // 0x0061CC90
    SlInstanceParticleSystem* CreateAddInstance(unsigned int);  // 0x0061D060
    void Shutdown();  // 0x0061D690

    SePointerArray m_emitters; // +0x0
    SePointerArray m_affectors; // +0x20
    SePointerArray m_instances; // +0x40
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SlInstanceParticleAffector;
class SlInstanceParticleEmitter;
class SlParticleContainer;
class SlParticleStyle;

class SlInstanceParticleSystem
{
public:
    // m_uFlags, as the bit fields. Guessed: the names.
    enum
    {
        kFlag_Active = 0x1,
        kFlag_Rendering = 0x2
    };

    void RemoveEmitter(SlInstanceParticleEmitter*);  // 0x0061E170 inline (SlParticle/Common/SlInstanceParticleSystem.inl)
    void Lock() { m_semaphore.Wait(); m_semaphore.Wait(); }  // both counts of the semaphore taken. Name guessed
    void RemoveAffector(SlInstanceParticleAffector*);  // 0x0061BA30
    void Unlock();  // 0x0061C800
    void Shutdown();  // 0x0061C890
    void TickContainers();  // 0x0061C960
    void ResetParticles();  // 0x0061C9D0 [scored]
    void EndUpdate(float);  // 0x0061CA20
    void Trigger();  // 0x0061CA80 [callgraph2]
    SlInstanceParticleSystem();  // 0x0061CCD0
    ~SlInstanceParticleSystem();  // 0x0061CDD0
    void Init(SlDefinitionParticleSystem*);  // 0x0061CEB0
    SlParticleContainer * RegisterParticleStyle(SlParticleStyle*);  // 0x0061CF60
    void AddEmitter(SlInstanceParticleEmitter*);  // 0x0061D100
    void FlushAndRebuildContainers();  // 0x0061D1B0
    void Update(float);  // 0x0061D290
    // RemoveEmitter(SlInstanceParticleEmitter*);  // 0x0061E170

    SlSemaphoreSlow m_semaphore; // +0x0
    SeWeakPtr<SlDefinitionParticleSystem > m_pDefinition; // +0xC
    union { unsigned int m_uFlags; struct { unsigned int m_bActive : 1; unsigned int m_bRendering : 1; }; }; // +0x14
    unsigned int m_count; // +0x18
    SePointerArray m_containers; // +0x1C
    SePointerArray m_emitters; // +0x3C
    SePointerArray m_affectors; // +0x5C
    SlAABB_MinMax m_bounds[2]; // +0x80
    SlMutex m_mutex; // +0xC0
};
