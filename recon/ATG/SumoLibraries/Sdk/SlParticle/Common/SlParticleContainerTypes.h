#pragma once
// Hand-written. A particle container's frame buffer (two of them from SlParticleContainer, laid out from the
// container's constructor, Init, AllocateBuffers and Tick in ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleContainer.cpp
// and the container tasks).
// The two buffers are swapped each frame: capacity, live count, the particles spawned this frame (made live
// when the bounds are updated), then ten streams of one vector per particle and the bounds of the live
// particles. The streams: 0 the age (x age, y life, z the frame it was born, w a random 0..256), 1 the
// position (w the rotation in turns), 2 the velocity (w the spin), 3 the colour multiplier (w the alpha
// fade), 4 the colour, 5 the scale multiplier, 6 the size, 7 the texture rectangle, 8 and 9 the sprite's
// corner vectors.
// A spawn event (0x70 bytes, in the container's SlParticleSpawnEventArray) is where an emitter is and was
// this frame and how many particles it asks for; the reserve task grants it what fits from the first free
// slot.
// Not verified against the running game. The names are assumed.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <string.h>

namespace SlSimdMath { class SlVector4; }

class SlParticleContainer;
class SlInstanceParticleEmitter;

// the streams of a buffer, m_streams indexes (Guessed: the names)
enum
{
	kStream_Age = 0,
	kStream_Position = 1,
	kStream_Velocity = 2,
	kStream_ColourScale = 3,
	kStream_Colour = 4,
	kStream_Scale = 5,
	kStream_Size = 6,
	kStream_TexRect = 7,
	kStream_CornerX = 8,
	kStream_CornerY = 9
};

struct SlParticleContainerBuffer
{
	// the bounds set twice, as constant vectors and then as splats.
	SlParticleContainerBuffer() : m_capacity(0), m_count(0), m_spawned(0), m_frameCount(0)
	{
		SlSimdMath::SlVec(10000000.0f, 10000000.0f, 10000000.0f, 10000000.0f).Store(m_min);
		SlSimdMath::SlVec(-10000000.0f, -10000000.0f, -10000000.0f, -10000000.0f).Store(m_max);
		SlSimdMath::SlVec::Splat(10000000.0f).Store(m_min);
		SlSimdMath::SlVec::Splat(-10000000.0f).Store(m_max);
		memset(m_streams, 0, sizeof(m_streams));
	}

	unsigned int m_capacity;                // +0x00 particles
	unsigned int m_count;                   // +0x04 live
	unsigned int m_spawned;                 // +0x08
	unsigned int m_frameCount;                // +0x0C
	SlSimdMath::SlVector4* m_streams[10]; // +0x10 one vector per particle each
	unsigned int m_unknown38[2];            // +0x38
	SlSimdMath::SlVector4 m_min;          // +0x40
	SlSimdMath::SlVector4 m_max;          // +0x50
};

struct SlParticleSpawnEvent
{
	SlSimdMath::SlMatrix4 m_world;                // +0x00
	SlSimdMath::SlVector4 m_previousPosition;     // +0x40
	SlParticleContainer* m_pContainer;            // +0x50
	unsigned int m_spawnFlags;                       // +0x54
	SlInstanceParticleEmitter* m_pEmitter;        // +0x58
	unsigned int m_spawnDelay;                       // +0x5C
	unsigned int m_requested;                       // +0x60
	unsigned int m_granted;                         // +0x64
	int m_first;                                    // +0x68 the first slot granted
	float m_dt;                                     // +0x6C
};

class SlInstanceParticleAffector;

// the data of the particle tasks: a spawn event's (SlParticle_SpawnParticles), an affector's
// (SlParticle_Platform::ms_AffectorThreadFuncs) and a container update's (eight bytes of the
// frame's particle memory)
struct SlParticleSpawnTaskData
{
	SlParticleSpawnEvent* m_pEvent;
	unsigned int m_random;
};

struct SlParticleAffectorTaskData
{
	SlParticleContainer* m_pContainer;
	SlInstanceParticleAffector* m_pAffector;
};

struct SlParticleContainerTaskData
{
	SlParticleContainer* m_pContainer;
	unsigned int m_random;
};
