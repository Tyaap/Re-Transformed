#include "SlParticleEmitter.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlUtils/Common/SlRamp.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlParticleSystem.h"
#include "SlInstanceParticleSystem.inl"
#include "SlParticleContainer.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticleAffector.h"
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <new>
#include "SlParticle/Common/SlParticle.h"

float SlParticle::ms_fSpawnRateMultiplier = 1.0f;  // 0x00B15468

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
	m_padCC = 0xADADADAD;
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
	m_pad118 = 0xADADADAD;
	m_pad11C = 0xADADADAD;
	SlSimdMath::SlMat::Identity().Store(m_frameWorld);
	m_frameWorldStep = 0;
	m_frameFixedSpawn = 0;
	m_burstLeft = 0.0f;
	m_emissionStarts = 1;
}

void SlInstanceParticleEmitter::AddToSystem(SlInstanceParticleSystem* system)
{
	if (m_pSystem == 0)
	{
		m_pSystem = system;
		m_pSystem->AddEmitter(this);
	}
}

// the emitter takes its definition's WaitForTrigger timing flag and a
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
	m_burstLeft = 0.0f;
	m_emissionStarts = 1;
	m_carried = 0.0f;
}

// Triggering an emitter turns it on (m_bOn), restarts its timing and clears m_bWaitForTrigger.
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
// last position
void SlRampf32::GetValue(float position, float* value) const
{
	if (m_pLookup != 0)
	{
		if (m_lookupDirty != 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlUtils/Common/SlRamp.h", 270);
			SlDebugPrintf(SlDebugLevel_Error, "SlRamp::GetValue(). Ramp Lookup Table needs Rebuilding! Rebuild Table after setting ElementPositions.");
			return;
		}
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

// The particles to spawn this step.
// Not in the original: how many do not depend on the step. The original asked once a step whether a burst was on and spawned
// for the whole step, so a burst had its rate times its length rounded up to steps: the picture in a racer's transformation,
// 100 a second for 0.001 s, was one particle from a 60 Hz tick and none from a short frame. Here an emission's first particle
// comes at its start and the others 1 / rate apart, as long as it lasts: its rate times its length, rounded up. An emission is a
// constant emitter's from its trigger, or a burst with those that follow it without a gap; the steps' parts of it, and as many
// bursts as a step covers, are added up exactly.
void SlInstanceParticleEmitter::Update(float dt)
{
	m_spawnCount = 0;
	const unsigned int flags = m_uFlags;
	if ((flags & kFlag_WaitForTrigger) != 0 || (flags & kFlag_On) == 0 || m_pStyle == 0 || dt <= 0.0f)
	{
		return;
	}
	const SlDefinitionParticleEmitter* const definition = m_pDefinition;
	const SlParticleEmitterTimingParams& timing = definition->m_timingParams;
	if (m_startDelay > FLT_EPSILON)
	{
		m_startDelay -= dt;
		if (!(m_startDelay <= 0.0f))
		{
			return;
		}
		// (what is left of the step, where the original went on with all of it)
		dt = -m_startDelay;
		m_startDelay = 0.0f;
		if (dt <= 0.0f)
		{
			return;
		}
	}
	const float modifiedRate = (flags & kFlag_RateAsIs) != 0 ? m_fSpawnRateModifier : timing.m_fSpawnRate * m_fSpawnRateModifier;
	float perSecond = modifiedRate * SlParticle::ms_fSpawnRateMultiplier;
	if ((timing.m_uiFlags & SlParticleEmitterTimingParams::kFlag_SpawnRateNoise) != 0)
	{
		// smoothed gradient noise over the noise table, between the definition's noise rate and
		// the emitter's own
		const float t = m_fNoiseOffset + m_noiseTime;
		const float base = static_cast<float>(floor(t));
		const float next = base + 1.0f;
		const float fraction = t - base;
		const float smooth = 3.0f * fraction * fraction - 2.0f * pow(fraction, 3.0f);
		const float behind = t - next;
		const float upper = behind * g_SlParticle_NoiseTable[static_cast<unsigned int>(static_cast<int>(next)) & 0xFF];
		const float lower = g_SlParticle_NoiseTable[static_cast<unsigned int>(static_cast<int>(base)) & 0xFF] * fraction;
		const float noise = smooth * upper + lower * (1.0f - smooth);
		const float mix = (1.0f - (1.0f - noise) * (1.0f - noise)) * 0.5f + 0.5f;
		perSecond = mix * timing.m_fSpawnRateNoiseAdd + perSecond * (1.0f - mix);
	}
	int spawning = 0;
	float whole = 0.0f;           // the particles of the emissions that ended in this step
	float pending = m_carried;    // those of the one that is on, with the last step's fraction
	if ((timing.m_uiFlags & SlParticleEmitterTimingParams::kFlag_ConstantSpawn) == 0)
	{
		const int repeats = timing.m_iNumSpawns;
		float time = dt;  // what is left of the step
		for (;;)
		{
			if (m_burstLeft > 0.0f)
			{
				spawning = 1;
				float rate = perSecond;
				const SlRampf32* const ramp = definition->m_pBurstShape;
				if (ramp != 0)
				{
					float shape = 0.0f;
					ramp->GetValue(1.0f - m_burstLeft / m_burstLength, &shape);
					rate *= shape;
				}
				const float part = time < m_burstLeft ? time : m_burstLeft;
				bool started = false;
				if (rate > 0.0f)
				{
					started = m_emissionStarts != 0;
					pending += rate * part + (started ? 1.0f : 0.0f);
					m_emissionStarts = 0;
				}
				m_burstLeft -= part;
				if (m_burstLeft <= 0.00001f)
				{
					m_burstLeft = 0.0f;
					if (m_burstGap > 0.0f || (repeats >= 0 && m_bursts >= repeats))
					{
						// the emission's end: a particle due just then is not part of it (nor by the sum's rounding)
						pending -= 0.001f;
						const float least = started ? 1.0f : 0.0f;
						whole += static_cast<float>(floor(pending > least ? pending : least));
						pending = 0.0f;
					}
				}
			}
			if (time < m_burstTimer)
			{
				m_burstTimer -= time;
				break;
			}
			time -= m_burstTimer;
			m_burstTimer = 0.0f;
			if (repeats >= 0 && m_bursts >= repeats)
			{
				if ((timing.m_uiFlags & SlParticleEmitterTimingParams::kFlag_WaitForTrigger) != 0)
				{
					m_uFlags = flags | kFlag_WaitForTrigger;
				}
				break;
			}
			if (m_bursts == 0 || m_burstGap > 0.0f)
			{
				m_emissionStarts = 1;
			}
			m_burstGap = static_cast<float>(rand() % 10000) / 10000.0f * timing.m_fSpawnDelayRandom + timing.m_fSpawnDelay;
			m_burstLength = static_cast<float>(rand() % 10000) / 10000.0f * timing.m_fSpawnDurationRandom + timing.m_fSpawnDuration;
			++m_bursts;
			m_burstLeft = m_burstLength > 0.0f ? m_burstLength : 0.0f;
			if (m_burstLeft == 0.0f)
			{
				// a burst without a length: a second's particles at once
				whole += perSecond;
				pending = 0.0f;
			}
			const float period = m_burstLeft + m_burstGap;
			m_burstTimer = period > 0.001f ? period : 0.001f;  // (so that a step's bursts come to an end)
		}
	}
	else
	{
		spawning = 1;
		if (perSecond > 0.0f)
		{
			pending += dt * perSecond + (m_emissionStarts != 0 ? 1.0f : 0.0f);
			m_emissionStarts = 0;
		}
	}
	if (definition->m_spawnParams.m_flagBits.m_interFrameInterpolation != 0 && (timing.m_uiFlags & SlParticleEmitterTimingParams::kFlag_ParticlesPerMetre) != 0)
	{
		// (the fraction is kept without a burst too, where the original dropped it every step)
		using namespace SlSimdMath;
		const float moved = Sqrt(LengthSq3(SlVec(m_world.row[3]) - SlVec(m_previousWorld.row[3]))).X();
		pending += timing.m_fPPM * moved * m_fSpawnRateModifier;
	}
	if ((timing.m_uiFlags & SlParticleEmitterTimingParams::kFlag_SpawnRateNoise) != 0 && spawning != 0)
	{
		m_noiseTime = dt * timing.m_fSpawnRateNoiseSpeed + m_noiseTime;
	}
	const float spawn = whole + pending;
	const float count = static_cast<float>(floor(spawn));
	m_spawnCount = count >= 65535.0f ? 0xFFFF : (count > 0.0f ? static_cast<unsigned int>(count) : 0u);
	m_carried = spawn - count;
}

SlInstanceParticleEmitter* SlDefinitionParticleEmitter::Instance(SlInstanceParticleSystem* system)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlInstanceParticleEmitter), 16);
	SlInstanceParticleEmitter* emitter = 0;
	if (memory != 0 && (emitter = new (memory) SlInstanceParticleEmitter()) != 0)
	{
		emitter->Init(this, system);
	}
	return emitter;
}

void SlInstanceParticleEmitter::RemoveFromOwnerSystem()
{
	if (m_pSystem != 0)
	{
		m_pSystem->RemoveEmitter(this);
		m_pSystem = 0;
		m_pStyle = 0;
	}
}
