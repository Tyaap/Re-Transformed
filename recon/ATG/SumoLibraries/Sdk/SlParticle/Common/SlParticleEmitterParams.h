#pragma once
// The timing parameters of a particle emitter, kept by a definition node and copied into its library emitter.

struct SlParticleEmitterTimingParams
{
	enum
	{
		kFlag_ConstantSpawn = 0x1,
		kFlag_WaitForTrigger = 0x2,
		kFlag_ParticlesPerMetre = 0x4,
		kFlag_SpawnRateNoise = 0x8
	};

	// the defaults (constant spawn, one a second for one second, no limit on the number of spawns)
	SlParticleEmitterTimingParams()
	{
		m_uiFlags = kFlag_ConstantSpawn;
		m_fSpawnRate = 1.0f;
		m_fSpawnDuration = 1.0f;
		m_fSpawnDurationRandom = 0.0f;
		m_iNumSpawns = -1;
		m_fSpawnDelay = 1.0f;
		m_fSpawnDelayRandom = 0.0f;
		m_fInitialDelay = 0.0f;
		m_fInitialDelayRandom = 0.0f;
		m_fPPM = 0.0f;
		m_fSpawnRateNoiseAdd = 0.0f;
		m_fSpawnRateNoiseSpeed = 0.0f;
	}

	unsigned int m_uiFlags; // +0x00
	float m_fSpawnRate; // +0x04
	float m_fSpawnDuration; // +0x08
	float m_fSpawnDurationRandom; // +0x0C
	int m_iNumSpawns; // +0x10
	float m_fSpawnDelay; // +0x14
	float m_fSpawnDelayRandom; // +0x18
	float m_fInitialDelay; // +0x1C
	float m_fInitialDelayRandom; // +0x20
	float m_fPPM; // +0x24 (particles per metre)
	float m_fSpawnRateNoiseAdd; // +0x28
	float m_fSpawnRateNoiseSpeed; // +0x2C
};

#include "SlMaths/Common/SlVector4.h"
#include "SlParticleSpawnFlags.h"

class SlParticleEmitterSpawnParams
{
public:
	SlParticleEmitterSpawnParams();
	SlParticleEmitterSpawnParams& operator=(const SlParticleEmitterSpawnParams&);

	// m_shape values; enumerator names from the EmitterShape attribute enum strings, Guessed: the type name
	enum EShape
	{
		Shape_Default, Shape_Eliptical, Shape_BoxFrameXY
	};

	SlSimdMath::SlVector4 m_positionAngle; // +0x0
	SlSimdMath::SlVector4 m_positionAngleRandom; // +0x10
	SlSimdMath::SlVector4 m_velocitySpin; // +0x20
	SlSimdMath::SlVector4 m_velocitySpinRandom; // +0x30
	int m_shape; // +0x40
	union { unsigned int m_flags; SlParticleSpawnFlagBits m_flagBits; }; // +0x44
	float m_radiusA; // +0x48
	float m_radiusB; // +0x4C
	float m_radialStart; // +0x50
	float m_radialSize; // +0x54
	float m_polarStart; // +0x58
	float m_polarSize; // +0x5C
	float m_emitterVelocityMul; // +0x60
	float m_offsetU; // +0x64
	float m_offsetV; // +0x68
	unsigned int m_debugFill; // +0x6C
};
