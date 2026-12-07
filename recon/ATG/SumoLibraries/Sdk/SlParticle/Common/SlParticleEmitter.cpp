#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlMemory/Common/SlMemory.h"
#include <stdlib.h>

#include "SlUtils/Common/SlRamp.h"
#include <math.h>
#include <float.h>
#include <new>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlInstanceParticleSystem.inl"
#include "SlParticleContainer.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleAffector.h"

float g_SlParticle_RateScale = 1.0f;                                  // 0x00B15468

void SlInstanceParticleEmitter::SetPreviousWorld(const SlSimdMath::SlMatrix4& world)
{
	SlSimdMath::CopyMatrix(m_previousWorld, world);
}

void SlInstanceParticleEmitter::SpawnFixedNumParticles(unsigned int count, float)
{
	m_spawnCount = count;
}

SlDefinitionParticleEmitter::~SlDefinitionParticleEmitter()
{
}

void SlDefinitionParticleEmitter::Shutdown()
{
}

void SlDefinitionParticleEmitter::Init()
{
	SlSimdMath::SlMat::Identity().Store(m_transform);
}

SlInstanceParticleEmitter::SlInstanceParticleEmitter()
{
	m_fLifeMul = 1.0f;
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(m_scaleMul);
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(m_colourMul);
	SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(m_velocityMul);
	m_fOffsetU = 0.0f;
	m_fOffsetV = 0.0f;
	m_unknownCC = 0xADADADAD;
	m_unknownD0 = 0;
	m_unknownD4 = 0;
	m_fSpawnRateModifier = 1.0f;
	m_bursts = 0;
	m_carried = 0.0f;
	m_uFlags = kFlag_On;
	m_burstTimer = 0.0f;
	m_burstGap = 0.0f;
	m_burstLength = 0.0f;
	m_startDelay = 0.0f;
	m_noiseTime = 0.0f;
	m_fNoiseOffset = 0.0f;
	SlSimdMath::SlMat::Identity().Store(m_world);
	SlSimdMath::SlMat::Identity().Store(m_previousWorld);
	m_unknown118 = 0xADADADAD;
	m_unknown11C = 0xADADADAD;
}

void SlInstanceParticleEmitter::AddToSystem(SlInstanceParticleSystem* system)
{
	if (m_pSystem == 0)
	{
		m_pSystem = system;
		m_pSystem->AddEmitter(this);
	}
}

// ResetTimingVariables: the emitter takes its definition's WaitForTrigger timing flag and a
// random start delay between the initial delay and that plus its random part (m_burstTimer,
// m_startDelay); m_carried and m_bursts restart.

void SlInstanceParticleEmitter::ResetTimingVariables()
{
	const SlParticleEmitterTimingParams& timing = m_pDefinition->m_timingParams;
	m_uFlags = m_uFlags ^ ((timing.m_uiFlags ^ m_uFlags) & kFlag_WaitForTrigger);
	const float delay = (static_cast<float>(rand() % 10000) / 10000.0f) * timing.m_fInitialDelayRandom +
		timing.m_fInitialDelay;
	m_bursts = 0;
	m_startDelay = delay;
	m_burstTimer = delay;
	m_carried = 0.0f;
}
// Triggering an emitter sets its flag 1, restarts its timing and clears flag 2.
//
// Members are typed.

void SlInstanceParticleEmitter::Trigger()
{
	m_bOn = 1;
	ResetTimingVariables();
	m_bWaitForTrigger = 0;
}

// the larger of two values (returned by value)
float SlMax(const float& a, const float& b)
{
	return a > b ? a : b;
}

void SlInstanceParticleEmitter::SendSpawnEvent(float dt)
{
	if (m_bOn == 0)
	{
		return;
	}
	const unsigned int count = m_spawnCount;
	if (count != 0)
	{
		m_pStyle->AddSpawnEvent(count, this, m_world, m_previousWorld, dt);
	}
}

// the value at a position: through the lookup table (by the position in 256 steps) when there is
// one and it is current, else by searching the elements; outside the elements, the first or
// last position (as the PC code has it)
void SlRampf32::GetValue(float position, float* value) const
{
	if (m_pLookup != 0)
	{
		if (m_lookupDirty != 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlUtils/Common/SlRamp.h", 0x10E);
			SlDebugPrintf(SlDebugLevel_Error, "SlRamp::GetValue(). Ramp Lookup Table needs Rebuilding! Rebuild Table after setting ElementPositions.");
			return;
		}
		// the clamps evaluate their expression at each use (no rounded local), as SlRampVector4 has it
		const unsigned int index = m_pLookup[static_cast<unsigned char>(
			0.0 > position * 255.0f ? 0.0 : (position * 255.0f > 255.0 ? 255.0 : position * 255.0f))];
		const float* const segment = m_pPositions + index;
		const float fraction = 0.0f > (position - segment[0]) / (segment[1] - segment[0]) ? 0.0f
			: ((position - segment[0]) / (segment[1] - segment[0]) > 1.0f ? 1.0f : (position - segment[0]) / (segment[1] - segment[0]));
		const float delta = m_pValues[index + 1] - m_pValues[index];
		*value = delta * fraction + m_pValues[index];
		return;
	}
	const unsigned int count = m_count;
	for (unsigned char i = 0; i < count - 1; ++i)
	{
		if (m_pPositions[i] <= position && position < m_pPositions[i + 1])
		{
			const float fraction = (position - m_pPositions[i]) / (m_pPositions[i + 1] - m_pPositions[i]);
			const float delta = m_pValues[i + 1] - m_pValues[i];
			*value = delta * fraction + m_pValues[i];
			return;
		}
	}
	if (m_pPositions[0] >= position)
	{
		*value = m_pPositions[0];
	}
	else if (m_pPositions[count - 1] <= position)
	{
		*value = m_pPositions[count - 1];
	}
}

// the definition's transform as both transforms, timing restarted, and a place in the system
void SlInstanceParticleEmitter::Init(SlDefinitionParticleEmitter* definition, SlInstanceParticleSystem* system)
{
	m_pDefinition = definition;
	const SlSimdMath::SlMatrix4& world = definition->m_transform;
	SlSimdMath::CopyMatrix(m_world, world);
	SlSimdMath::CopyMatrix(m_previousWorld, world);
	ResetTimingVariables();
	if (m_pSystem == 0)
	{
		m_pSystem = system;
		m_pSystem->AddEmitter(this);
	}
}

// the particles to spawn this frame (see above)
void SlInstanceParticleEmitter::Update(float dt)
{
	m_spawnCount = 0;
	const unsigned int flags = m_uFlags;
	if ((flags & kFlag_WaitForTrigger) != 0 || (flags & kFlag_On) == 0 || m_pStyle == 0)
	{
		return;
	}
	const SlDefinitionParticleEmitter* const definition = m_pDefinition;
	int spawning = 0;
	if (m_startDelay > FLT_EPSILON)
	{
		m_startDelay -= dt;
		if (!(m_startDelay <= 0.0f))
		{
			return;
		}
		m_startDelay = 0.0f;
	}
	const float rate = (flags & kFlag_RateAsIs) != 0 ? m_fSpawnRateModifier : definition->m_timingParams.m_fSpawnRate * m_fSpawnRateModifier;
	const float perSecond = rate * g_SlParticle_RateScale;
	float spawn = 0.0f;
	if ((definition->m_timingParams.m_uiFlags & SlParticleEmitterTimingParams::kFlag_ConstantSpawn) == 0)
	{
		m_burstTimer -= dt;
		if (m_burstTimer < 0.0f)
		{
			const int repeats = definition->m_timingParams.m_iNumSpawns;
			if (repeats < 0 || m_bursts < repeats)
			{
				m_burstGap = static_cast<float>(rand() % 10000) / 10000.0f * definition->m_timingParams.m_fSpawnDelayRandom + definition->m_timingParams.m_fSpawnDelay;
				const float length = static_cast<float>(rand() % 10000) / 10000.0f * definition->m_timingParams.m_fSpawnDurationRandom + definition->m_timingParams.m_fSpawnDuration;
				++m_bursts;
				m_burstLength = length;
				m_burstTimer = length + m_burstGap;
				if (m_burstLength <= 0.0f)
				{
					spawn = perSecond;
					m_carried = 0.0f;
				}
			}
			else
			{
				if ((definition->m_timingParams.m_uiFlags & SlParticleEmitterTimingParams::kFlag_WaitForTrigger) != 0)
				{
					m_uFlags = flags | kFlag_WaitForTrigger;
				}
				m_burstTimer = 0.0f;
			}
		}
		if (m_burstLength != 0.0f && m_burstGap < m_burstTimer)
		{
			spawn = m_carried + perSecond * dt;
			const SlRampf32* const ramp = definition->m_pBurstShape;
			if (ramp == 0)
			{
				spawning = 1;
			}
			else
			{
				const float zero = 0.0f;
				const float elapsed = m_burstTimer - m_burstGap;
				const float ratio = 1.0f - SlMax(zero, elapsed) / m_burstLength;
				float shape;
				ramp->GetValue(ratio, &shape);
				spawning = 1;
				spawn = shape * spawn;
			}
		}
	}
	else
	{
		spawning = 1;
		spawn = dt * perSecond + m_carried;
	}
	if (definition->m_spawnParams.m_flagBits.m_interFrameInterpolation != 0 && (definition->m_timingParams.m_uiFlags & SlParticleEmitterTimingParams::kFlag_ParticlesPerMetre) != 0)
	{
		using namespace SlSimdMath;
		const float moved = Sqrt(LengthSq3(SlVec(m_world.row[3]) - SlVec(m_previousWorld.row[3]))).X();
		spawn = definition->m_timingParams.m_fPPM * moved * m_fSpawnRateModifier + spawn;
	}
	if ((definition->m_timingParams.m_uiFlags & SlParticleEmitterTimingParams::kFlag_SpawnRateNoise) != 0 && spawning != 0)
	{
		// smoothed gradient noise over the noise table, between the definition's noise rate and
		// the emitter's own
		const float t = m_fNoiseOffset + m_noiseTime;
		const float base = static_cast<float>(floor(t));
		const float next = base + 1.0f;
		const float fraction = t - base;
		const float cube = static_cast<float>(pow(fraction, 3.0f));
		const float smooth = fraction * fraction * 3.0f - (cube + cube);
		const float upper = (t - next) * g_SlParticle_NoiseTable[static_cast<unsigned int>(static_cast<int>(next)) & 0xFF];
		const float lower = g_SlParticle_NoiseTable[static_cast<unsigned int>(static_cast<int>(base)) & 0xFF] * fraction;
		const float n = 1.0f - (smooth * upper + lower * (1.0f - smooth));
		const float mix = (1.0f - n * n) * 0.5f + 0.5f;
		spawn = m_carried + dt * (mix * definition->m_timingParams.m_fSpawnRateNoiseAdd + perSecond * (1.0f - mix));
		m_noiseTime = dt * definition->m_timingParams.m_fSpawnRateNoiseSpeed + m_noiseTime;
	}
	unsigned int count = static_cast<unsigned int>(static_cast<float>(floor(spawn)));
	if (count >= 0xFFFF)
	{
		count = 0xFFFF;
	}
	m_spawnCount = count;
	m_carried = spawn - static_cast<float>(m_spawnCount);
}

SlInstanceParticleEmitter* SlDefinitionParticleEmitter::CreateInstance(SlInstanceParticleSystem* system)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(0x120, 0x10);
	SlInstanceParticleEmitter* emitter = 0;
	if (memory != 0 && (emitter = new (memory) SlInstanceParticleEmitter()) != 0)
	{
		emitter->Init(this, system);
	}
	return emitter;
}

void SlInstanceParticleEmitter::RemoveFromSystem()
{
	if (m_pSystem != 0)
	{
		m_pSystem->RemoveEmitter(this);
		m_pSystem = 0;
		m_pStyle = 0;
	}
}
