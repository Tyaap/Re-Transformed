#pragma once
#include "SlParticleEmitterParams.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlUtils/Common/SlRamp.h"
#include "SlCore/Common/SeWeakPtr.h"

float SlMax(const float& a, const float& b);  // 0x00454730

class SePointerArray;
class SlInstanceParticleEmitter;
class SlInstanceParticleSystem;
class SlParticleStyle;

class SlDefinitionParticleEmitter
{
public:
	void Shutdown();  // 0x0075B850 (folded empty body; called by SlDefinitionParticleSystem::Shutdown)
	~SlDefinitionParticleEmitter();
	SlDefinitionParticleEmitter();  // 0x0051E540
	void AddToSystem(SePointerArray* system);  // 0x0051F530
	void Init();  // 0x0061D7B0
	SlInstanceParticleEmitter* Instance(SlInstanceParticleSystem* system);  // 0x0061E1C0

	SlSimdMath::SlMatrix4 m_transform; // +0x0
	SlParticleEmitterSpawnParams m_spawnParams; // +0x40
	SlParticleEmitterTimingParams m_timingParams; // +0xB0
	SeWeakPtr<SlParticleStyle> m_pStyle; // +0xE0
	const SlRampf32* m_pBurstShape; // +0xE8
	unsigned int m_unknownEC; // +0xEC
	unsigned int m_unknownF0; // +0xF0
	SeWeakPtr<SePointerArray> m_pSystem; // +0xF4
	unsigned int m_padFC; // +0xFC
};

class SlParticleContainer;
namespace SlSimdMath { class SlVector4; }

class SlInstanceParticleEmitter
{
public:
	// m_uFlags, as the bit fields. Guessed: the names.
	enum
	{
		kFlag_On = 0x1,
		kFlag_WaitForTrigger = 0x2,
		kFlag_RateAsIs = 0x40000
	};

	virtual ~SlInstanceParticleEmitter() {} // 0x00586470

	void SetPreviousWorld(const SlSimdMath::SlMatrix4& world);  // 0x0051E170
	void SpawnFixedNumParticles(unsigned int count, float);  // 0x0061D790
	SlInstanceParticleEmitter();  // 0x0061D7E0
	void AddToSystem(SlInstanceParticleSystem* system);  // 0x0061D8F0
	void ResetTimingVariables();  // 0x0061D920
	void Trigger();  // 0x0061D9A0
	void SendSpawnEvent(float dt);  // 0x0061D9C0
	void Init(SlDefinitionParticleEmitter* definition, SlInstanceParticleSystem* system);  // 0x0061DBC0
	void Update(float dt);  // 0x0061DC50
	void RemoveFromOwnerSystem();  // 0x0061E200

	SlSimdMath::SlMatrix4 m_world; // +0x10
	SlSimdMath::SlMatrix4 m_previousWorld; // +0x50
	SlSimdMath::SlVector4 m_scaleMul; // +0x90
	SlSimdMath::SlVector4 m_colourMul; // +0xA0
	SlSimdMath::SlVector4 m_velocityMul; // +0xB0
	float m_fLifeMul; // +0xC0
	float m_fOffsetU; // +0xC4
	float m_fOffsetV; // +0xC8
	unsigned int m_padCC; // +0xCC
	unsigned int m_unknownD0; // +0xD0
	unsigned int m_unknownD4; // +0xD4
	SeWeakPtr<SlDefinitionParticleEmitter> m_pDefinition; // +0xD8
	SeWeakPtr<SlInstanceParticleSystem> m_pSystem; // +0xE0
	SeWeakPtr<SlParticleContainer> m_pStyle; // +0xE8
	union
	{
		unsigned int m_uFlags;
		struct
		{
			unsigned int m_bOn : 1;
			unsigned int m_bWaitForTrigger : 1;
			unsigned int m_spawnCount : 16;
			unsigned int m_bRateAsIs : 1;
		};
	}; // +0xF0
	float m_fSpawnRateModifier; // +0xF4
	float m_carried; // +0xF8
	float m_burstTimer; // +0xFC
	float m_burstGap; // +0x100
	float m_burstLength; // +0x104
	int m_bursts; // +0x108
	float m_startDelay; // +0x10C
	float m_noiseTime; // +0x110
	float m_fNoiseOffset; // +0x114
	unsigned int m_pad118; // +0x118
	unsigned int m_pad11C; // +0x11C
	// Not in the original (uncapped, the particles stepped on each display frame: SeParticleManager_Frame): the
	// world the emitter spawned from at its last frame step, and that step's number (its previous world on the next)
	SlSimdMath::SlMatrix4 m_frameWorld;
	unsigned int m_frameWorldStep;
	// Not in the original (the same): the particles asked of the emitter outright (SpawnFixedNumParticles) since its
	// last frame step, kept across the step's update, which clears the count before the step's end sends it
	unsigned int m_frameFixedSpawn;
	// not in the original (Update): the time the burst still spawns for, and whether the emission's first particle is still due
	float m_burstLeft;
	unsigned int m_emissionStarts;
};
