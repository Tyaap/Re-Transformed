#include "SlMemory/Common/SlMemory.h"
#include "SlParticleContainer.h"
#include "SlMaths/Common/SlSimd.h"
#include "SePointerArray.h"
#include "SlParticleSystem.h"
#include "SlParticleEmitter.h"
#include "SlParticleAffectorClasses.h"
#include "SlParticleStyle.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlParticleContainerTypes.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlMutex.h"
#include "SlParticle.h"
#include <windows.h>
#include <string.h>
#include <new>
#include <xmmintrin.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const unsigned int kStreamCount = 10;

	// Not in the original: held while a spawn event is added. The particle thread (a dying particle's death emitter) and
	// the main thread (the emitters' spawns) add to one container in the same frame.
	SlMutex g_SlParticleContainer_SpawnLock;
}

// the number of streams per particle
void SlParticleContainer::InitBuffers(unsigned int streams, unsigned int)
{
	m_streams = streams;
}

void SlParticleContainer::ResetParticles()
{
	m_buffers[0].m_count = 0;
	m_buffers[0].m_spawned = 0;
	m_buffers[1].m_count = 0;
	m_buffers[1].m_spawned = 0;
}

// the frame time (also as a vector)
void SlParticleContainer::Update(float dt)
{
	m_dt = dt;
	m_dtSplat.X() = dt;
	m_dtSplat.Y() = dt;
	m_dtSplat.Z() = dt;
	m_dtSplat.W() = dt;
}

// one block for both buffers' streams (capacity vectors each); none when it cannot be had
void SlParticleContainer::AllocateBuffers()
{
	if (m_buffers[0].m_streams[0] != 0)
	{
		return;
	}
	SlSimdMath::SlVector4* memory = static_cast<SlSimdMath::SlVector4*>(g_SlParticleAllocator.m_pAllocLow(m_buffers[0].m_capacity * m_streams * 32, 16));
	if (memory == 0)
	{
		for (unsigned int buffer = 0; buffer < 2; ++buffer)
		{
			for (unsigned int stream = 0; stream < m_streams; ++stream)
			{
				m_buffers[buffer].m_streams[stream] = 0;
			}
		}
		return;
	}
	for (unsigned int buffer = 0; buffer < 2; ++buffer)
	{
		for (unsigned int stream = 0; stream < m_streams; ++stream)
		{
			m_buffers[buffer].m_streams[stream] = memory;
			memory += m_buffers[buffer].m_capacity;
		}
	}
}

void SlParticleContainer::DeleteBuffers()
{
	if (m_buffers[0].m_streams[0] != 0)
	{
		g_SlParticleAllocator.m_pFree(m_buffers[0].m_streams[0]);
		for (unsigned int buffer = 0; buffer < 2; ++buffer)
		{
			for (unsigned int stream = 0; stream < m_streams; ++stream)
			{
				m_buffers[buffer].m_streams[stream] = 0;
			}
		}
	}
}

// the frame's buffer header carried to the other buffer when that one has streams and nothing is
// pending; whether it could be
int SlParticleContainer::Tick()
{
	const LONG current = SlParticle::ms_ContainerWriteBuffer.Get();
	int result = 1;
	if (m_buffers[current ^ 1].m_streams[0] != 0)
	{
		if (m_buffers[current].m_spawned == 0)
		{
			m_buffers[current ^ 1].m_capacity = m_buffers[current].m_capacity;
			m_buffers[current ^ 1].m_count = m_buffers[current].m_count;
			m_buffers[current ^ 1].m_spawned = m_buffers[current].m_spawned;
			m_buffers[current ^ 1].m_frameCount = m_buffers[current].m_frameCount;
		}
		else
		{
			result = 0;
		}
	}
	++m_ticks;
	return result;
}

// the spawn-event array's inline members (only this file uses them)
inline void SlParticleSpawnEventArray::SetData(SlParticleSpawnEvent* data)
{
	if (m_pData != data)
	{
		m_pData = data;
	}
}

// the events freed; the array empty
inline void SlParticleSpawnEventArray::Free()
{
	if (m_pData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_pData);
		SetData(0);
	}
	m_used = 0;
	m_capacity = 0;
}

// room for count events (the old ones dropped) when there is less
inline void SlParticleSpawnEventArray::Reserve(unsigned int count)
{
	if (m_capacity < count)
	{
		Free();
		SetData(static_cast<SlParticleSpawnEvent*>(g_SlParticleAllocator.m_pAllocLow(count * sizeof(SlParticleSpawnEvent), 16)));
		if (m_pData != 0)
		{
			m_capacity = count;
		}
		m_used = 0;
	}
}

// room for another grow step of spawn events (the old ones kept)
int SlParticleSpawnEventArray::Add_grow()
{
	if (m_step == 0)
	{
		return 0;
	}
	SlParticleSpawnEvent* const events = static_cast<SlParticleSpawnEvent*>(g_SlParticleAllocator.m_pAllocLow((m_capacity + m_step) * sizeof(SlParticleSpawnEvent), 16));
	if (events == 0)
	{
		return 0;
	}
	if (m_pData != 0)
	{
		memcpy(events, m_pData, m_capacity * sizeof(SlParticleSpawnEvent));
		if (m_pData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pData);
		}
	}
	m_capacity += m_step;
	m_pData = events;
	return 1;
}

void SlParticleContainer::Shutdown()
{
	m_pStyle = 0;
	DeleteBuffers();
}

// the frame's affectors and spawn events forgotten (the events grown first when they were full)
void SlParticleContainer::ClearCaches()
{
	m_affectors.m_uCount = 0;
	if (m_events.m_used == m_events.m_capacity)
	{
		m_events.Add_grow();
	}
	m_spawned = 0;
	m_events.m_used = 0;
}

SlParticleContainer::SlParticleContainer()
{
	m_ticks = 0;
	m_streams = 0;
	m_dt = 0.0f;
	m_spawned = 0;
	m_updateFuncIndex = 1;
	m_pad160[0] = kFill;
	m_pad160[1] = kFill;
	m_pad160[2] = kFill;
	m_pad160[3] = kFill;
	m_pad154 = kFill;
	m_pad158 = kFill;
}

// a spawn event from an emitter (dropped, with a warning, when the events are full; they grow
// at the next frame's ClearCaches)
void SlParticleContainer::AddSpawnEvent(unsigned int count, SlInstanceParticleEmitter* emitter, const SlSimdMath::SlMatrix4& world,
	const SlSimdMath::SlMatrix4& previousWorld, float dt)
{
	const SlMutexLock lock(g_SlParticleContainer_SpawnLock);  // not in the original
	const unsigned int capacity = m_events.m_capacity;
	if (capacity == 0)
	{
		return;
	}
	if (m_events.m_used >= capacity)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "SlParticleContainer::AddSpawnEvent(): Spawn events starved. (if SL_DEBUG) -> Expanding array on next frame");
		return;
	}
	SlParticleSpawnEvent event;
	event.m_requested = count;
	event.m_pEmitter = emitter;
	event.m_dt = dt;
	event.m_world = world;
	event.m_spawnFlags = 0;
	event.m_spawnDelay = 0;
	event.m_granted = 0;
	event.m_previousPosition = previousWorld.row[3];
	event.m_pContainer = this;
	event.m_first = -1;
	unsigned int& used = m_events.m_used;
	if (used >= m_events.m_capacity)
	{
		m_events.Add_grow();
	}
	if (used < m_events.m_capacity)
	{
		m_events.m_pData[used] = event;
		++used;
	}
}

void SlParticleContainer::AddAffectorTask(SlInstanceParticleAffector* affector)
{
	m_affectors.Add(affector);
}

// the system's emitter of this style's definition kept for the spawn events; false while the
// system has none yet (true when the style has no emitter definition)
int SlParticleContainer::FindAndFixupSpawnEventEmitter()
{
	const SlParticleStyle* const style = m_pStyle;
	if (style == 0 || style->m_pDeathEmitter == 0)
	{
		return 1;
	}
	int found = 0;
	const SlInstanceParticleSystem* system = m_pSystem;
	if (system == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < system->m_emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[i]);
		if (emitter->m_pDefinition == m_pStyle->m_pDeathEmitter)
		{
			m_pEmitter = emitter;
			found = 1;
		}
		system = m_pSystem;
	}
	return found;
}

// the spawn events freed; the affectors' array frees itself
SlParticleContainer::~SlParticleContainer()
{
	m_events.Free();
}

// the system and style, both buffers sized for the particle count with empty bounds, room for
// four spawn events and eight affectors, and the spawn events' emitter found
void SlParticleContainer::Init(SlInstanceParticleSystem* system, SlParticleStyle* style, unsigned int count)
{
	m_pSystem = system;
	m_pStyle = style;
	for (unsigned int buffer = 0; buffer < 2; ++buffer)
	{
		m_buffers[buffer].m_capacity = count;
		m_buffers[buffer].m_count = 0;
		m_buffers[buffer].m_spawned = 0;
		SlSimdMath::SlVec::Splat(SL_F32_AABB_MAX).Store(m_buffers[buffer].m_min);
		SlSimdMath::SlVec::Splat(-SL_F32_AABB_MAX).Store(m_buffers[buffer].m_max);
	}
	m_events.Reserve(4);
	m_events.m_step = 4;
	if (m_affectors.m_uCapacity < 8)
	{
		if (m_affectors.m_ppData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_affectors.m_ppData);
			m_affectors.m_ppData = 0;
		}
		m_affectors.m_uCount = 0;
		m_affectors.m_uCapacity = 0;
		m_affectors.m_ppData = static_cast<void**>(g_SlParticleAllocator.m_pAllocLow(8 * sizeof(void*), 16));
		if (m_affectors.m_ppData != 0)
		{
			memset(m_affectors.m_ppData, 0, 8 * sizeof(void*));
			m_affectors.m_uCapacity = 8;
		}
		m_affectors.m_uCount = 0;
	}
	m_affectors.m_uGrowBy = 8;
	FindAndFixupSpawnEventEmitter();
	m_ticks = 0;
}

void SlParticleContainer_Sprite::Init(SlInstanceParticleSystem* system, SlParticleStyle* style, unsigned int count)
{
	SlParticleContainer::Init(system, style, count);
	InitBuffers(kStreamCount, count);
}
