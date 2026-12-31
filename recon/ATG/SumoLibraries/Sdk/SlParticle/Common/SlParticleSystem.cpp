#include "SlMemory/Common/SlMemory.h"
#include "SlParticleAffectorClasses.h"
#include "SlParticleContainer.h"
#include "SePointerArray.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlParticleSystem.h"
#include "SlParticleEmitter.h"
#include "SlParticleStyle.h"
#include "SlParticle_Platform.h"
#include "SlInterlockedS32.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticle.h"
#include <windows.h>
#include <string.h>
#include <new>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const float kBoundsEmptyMin = SL_F32_AABB_MAX;              // an empty box's minimum and maximum, splatted
	const float kBoundsEmptyMax = -SL_F32_AABB_MAX;
}

namespace
{
	// not in the original: two threads locking a system at once could take one count each and wait for ever
	SlMutex g_SlInstanceParticleSystem_LockingLock;
}

void SlInstanceParticleSystem::Lock()
{
	const SlMutexLock lock(g_SlInstanceParticleSystem_LockingLock);
	m_semaphore.Wait();
	m_semaphore.Wait();
}

// the semaphore's two counts given back
void SlInstanceParticleSystem::Unlock()
{
	m_semaphore.Signal();
	m_semaphore.Signal();
}

// the containers shut down and freed, the arrays freed (emitters and affectors must be gone)
void SlInstanceParticleSystem::Shutdown()
{
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->Shutdown();
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
		if (container != 0)
		{
			container->~SlParticleContainer();
			g_SlParticleAllocator.m_pFree(container);
		}
	}
	if (m_emitters.m_uCount != 0 || m_affectors.m_uCount != 0)
	{
		SlDebugPrintf(SlDebugLevel_Error, "System Still Has Emitter/Affector Pointers. Cleanup not complete. Memory Leak Or Access Violation Likely!");
	}
	if (m_containers.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_containers.m_ppData);
		m_containers.m_ppData = 0;
	}
	m_containers.m_uCount = 0;
	m_containers.m_uCapacity = 0;
	if (m_emitters.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_emitters.m_ppData);
		m_emitters.m_ppData = 0;
	}
	m_emitters.m_uCount = 0;
	m_emitters.m_uCapacity = 0;
	if (m_affectors.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_affectors.m_ppData);
		m_affectors.m_ppData = 0;
	}
	m_affectors.m_uCount = 0;
	m_affectors.m_uCapacity = 0;
}

// each container ticked; one with both buffers empty gives its buffers back
void SlInstanceParticleSystem::TickContainers()
{
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
		if (container != 0)
		{
			container->Tick();
			if (container->m_buffers[0].m_streams[0] != 0 && container->m_buffers[0].m_count == 0 && container->m_buffers[0].m_spawned == 0 &&
				container->m_buffers[1].m_streams[0] != 0 && container->m_buffers[1].m_count == 0 && container->m_buffers[1].m_spawned == 0)
			{
				container->DeleteBuffers();
			}
		}
	}
}

void SlInstanceParticleSystem::ResetParticles()
{
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->ResetParticles();
	}

	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i])->ResetTimingVariables();
	}
}

// each active system's emitters send their spawn events (their containers' buffers made first)
void SlInstanceParticleSystem::EndUpdate(float dt)
{
	if (m_bActive == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i]);
		if (emitter->m_spawnCount != 0)
		{
			emitter->m_pStyle->AllocateBuffers();
		}
		static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i])->SendSpawnEvent(dt);
	}
}

void SlInstanceParticleSystem::Trigger()
{
	m_uFlags = m_uFlags | (kFlag_Active | kFlag_Rendering);

	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i])->Trigger();
	}

	for (unsigned int i = 0; i < m_affectors.m_uCount; ++i)
	{
		static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[i])->Trigger();
	}
}

// room for at least a number of items (the old ones dropped), all empty
void SePointerArray::Reserve(unsigned int capacity)
{
	if (capacity <= m_uCapacity)
	{
		return;
	}
	if (m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_ppData);
		m_ppData = 0;
	}
	m_uCount = 0;
	m_uCapacity = 0;
	void** const data = static_cast<void**>(g_SlParticleAllocator.m_pAllocLow(capacity * sizeof(void*), 16));
	m_ppData = data;
	if (m_ppData != 0)
	{
		memset(m_ppData, 0, capacity * sizeof(void*));
		m_uCapacity = capacity;
	}
	m_uCount = 0;
}

// the arrays' own constructors make them empty
SlDefinitionParticleSystem::SlDefinitionParticleSystem()
{
}

// the arrays' own destructors free them (instances, affectors, then emitters)
SlDefinitionParticleSystem::~SlDefinitionParticleSystem()
{
}

// room for 16 instances, 8 emitter and 4 affector definitions
void SlDefinitionParticleSystem::Init()
{
	m_instances.Reserve(16);
	m_instances.m_uGrowBy = 16;
	m_emitters.Reserve(8);
	m_emitters.m_uGrowBy = 8;
	m_affectors.Reserve(4);
	m_affectors.m_uGrowBy = 4;
}

// no definition, no particle limit, empty bounds; active and rendering
SlInstanceParticleSystem::SlInstanceParticleSystem() : m_uFlags(0), m_count(0xFFFFFFFF)
{
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[0].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[0].m_max);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[1].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[1].m_max);
	m_uFlags |= kFlag_Active | kFlag_Rendering;
}

// the members free themselves (the mutex, the arrays, then the semaphore)
SlInstanceParticleSystem::~SlInstanceParticleSystem()
{
}

// the definition, empty bounds, room for 8 emitters, 8 containers and 4 affectors, and the
// semaphore with both counts free
void SlInstanceParticleSystem::Init(SlDefinitionParticleSystem* definition)
{
	m_pDefinition = definition;
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[0].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[0].m_max);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[1].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[1].m_max);
	m_emitters.Reserve(8);
	m_containers.Reserve(8);
	m_affectors.Reserve(4);
	m_semaphore.m_max = 2;
	InterlockedExchange(&m_semaphore.m_count, 2);
	if (m_semaphore.m_hSemaphore == INVALID_HANDLE_VALUE)
	{
		m_semaphore.m_hSemaphore = CreateSemaphoreA(0, 0, 1000, 0);
	}
}

// the container for a particle style: the existing one, else a new sprite container (styles of
// type 0 only) sized to the style's or the system's limit, whichever is smaller
SlParticleContainer* SlInstanceParticleSystem::RegisterParticleStyle(SlParticleStyle* style)
{
	if (style == 0)
	{
		return 0;
	}
	const unsigned int containerCount = m_containers.m_uCount;
	if (containerCount != 0)
	{
		for (unsigned int i = 0; i < containerCount; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
			if (container->m_pStyle == style)
			{
				return container;
			}
		}
	}
	SlParticleContainer* container = 0;
	if (style->m_type == 0)
	{
		void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlParticleContainer_Sprite), 16);
		if (memory != 0)
		{
			container = new (memory) SlParticleContainer_Sprite();
		}
		if (container != 0)
		{
			unsigned int count = style->m_count;
			if (m_count < count)
			{
				count = m_count;
			}
			container->Init(this, style, count);
			m_containers.Add(container);
		}
	}
	return container;
}

// a new instance of the system, listed; with its emitters and affectors made when asked
SlInstanceParticleSystem* SlDefinitionParticleSystem::CreateAddInstance(unsigned int withChildren)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlInstanceParticleSystem), 16);
	SlInstanceParticleSystem* instance = 0;
	if (memory == 0 || (instance = new (memory) SlInstanceParticleSystem()) == 0)
	{
		return instance;
	}
	instance->Init(this);
	m_instances.Add(instance);
	if (withChildren != 0)
	{
		for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
		{
			static_cast<SlDefinitionParticleEmitter*>(m_emitters.m_ppData[i])->Instance(instance);
		}
		for (unsigned int i = 0; i < m_affectors.m_uCount; ++i)
		{
			static_cast<SlDefinitionParticleAffector*>(m_affectors.m_ppData[i])->Instance(instance);
		}
	}
	return instance;
}

// an emitter listed, and given the container of its definition's style
void SlInstanceParticleSystem::AddEmitter(SlInstanceParticleEmitter* emitter)
{
	m_emitters.Add(emitter);
	SlParticleStyle* const style = emitter->m_pDefinition->m_pStyle;
	if (style != 0)
	{
		Lock();
		SlParticleContainer* const container = RegisterParticleStyle(style);
		emitter->m_pStyle = container;
		Unlock();
	}
}

// every container thrown away and made again for the emitters' styles
void SlInstanceParticleSystem::FlushAndRebuildContainers()
{
	Lock();
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
		container->Shutdown();
		if (container != 0)
		{
			container->~SlParticleContainer();
			g_SlParticleAllocator.m_pFree(container);
		}
	}
	m_containers.m_uCount = 0;
	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i]);
		if (emitter != 0 && emitter->m_pDefinition != 0)
		{
			SlParticleStyle* const style = emitter->m_pDefinition->m_pStyle;
			if (style != 0)
			{
				SlParticleContainer* const container = RegisterParticleStyle(style);
				if (emitter->m_pStyle != container)
				{
					emitter->m_pStyle = container;
				}
			}
		}
	}
	Unlock();
}

// the frame of an active system: listed for rendering, containers and emitters updated (the
// emitters' spawn counts added to their containers), affectors updated and matched with the
// containers they work on (both ways), and a container update task for each container with
// anything to do
void SlInstanceParticleSystem::Update(float dt)
{
	const LONG buffer = SlParticle::ms_ContainerWriteBuffer.Get();
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[static_cast<unsigned int>(buffer)].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[static_cast<unsigned int>(buffer)].m_max);
	if (m_bActive == 0)
	{
		return;
	}
	g_SlParticle_RenderSystems.Add(this);
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->ClearCaches();
		static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->Update(dt);
	}
	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(m_emitters.m_ppData[i]);
		emitter->Update(dt);
		SlParticleContainer* const container = emitter->m_pStyle;
		if (container != 0)
		{
			container->m_spawned += emitter->m_spawnCount;
		}
	}
	for (unsigned int i = 0; i < m_affectors.m_uCount; ++i)
	{
		SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[i]);
		affector->m_containers.m_uCount = 0;
		affector->Update(dt);
	}
	if (m_affectors.m_uCount != 0)
	{
		for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
			if (static_cast<int>(container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()].m_count) != 0 &&
				static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->m_pStyle != 0)
			{
				for (unsigned int j = 0; j < m_affectors.m_uCount; ++j)
				{
					SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j]);
					if ((static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->m_pStyle->m_affectorMask & (1u << affector->m_pDefinition->m_styleBit)) != 0 && affector->m_enabled != 0 && affector->m_strength != 0.0f)
					{
						container->AddAffectorTask(affector);
					}
				}
			}
		}
		for (unsigned int j = 0; j < m_affectors.m_uCount; ++j)
		{
			SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j]);
			if (affector->m_enabled == 0 || affector->m_strength == 0.0f)
			{
				continue;
			}
			for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
			{
				if (static_cast<int>(static_cast<SlParticleContainer*>(m_containers.m_ppData[i])->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()].m_count) == 0)
				{
					continue;
				}
				SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
				const SlParticleStyle* const style = container->m_pStyle;
				if (style != 0 && (style->m_affectorMask & (1u << static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j])->m_pDefinition->m_styleBit)) != 0 && static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j])->m_enabled != 0 && static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j])->m_strength != 0.0f)
				{
					static_cast<SlInstanceParticleAffector*>(m_affectors.m_ppData[j])->m_containers.Add(container);
				}
			}
		}
	}
	for (unsigned int i = 0; i < m_containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(m_containers.m_ppData[i]);
		SlParticle::ms_ContainerWriteBuffer.Get();
		const int live = static_cast<int>(container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()].m_count);
		const LONG other = SlParticle::ms_ContainerWriteBuffer.Get() ^ 1;
		if (static_cast<int>(container->m_buffers[other].m_count) + static_cast<int>(container->m_spawned) + live != 0)
		{
			SlParticle_Platform::AddContainerUpdateTask(container);
		}
	}
}

// the instances shut down and freed, then the emitter and affector definitions, and the arrays
void SlDefinitionParticleSystem::Shutdown()
{
	for (unsigned int i = 0; i < m_instances.m_uCount; ++i)
	{
		SlInstanceParticleSystem* const instance = static_cast<SlInstanceParticleSystem*>(m_instances.m_ppData[i]);
		instance->Shutdown();
		if (instance != 0)
		{
			instance->~SlInstanceParticleSystem();
			g_SlParticleAllocator.m_pFree(instance);
		}
	}
	for (unsigned int i = 0; i < m_emitters.m_uCount; ++i)
	{
		SlDefinitionParticleEmitter* const emitter = static_cast<SlDefinitionParticleEmitter*>(m_emitters.m_ppData[i]);
		emitter->Shutdown();
		if (emitter != 0)
		{
			g_SlParticleAllocator.m_pFree(emitter);
		}
	}
	for (unsigned int i = 0; i < m_affectors.m_uCount; ++i)
	{
		SlDefinitionParticleAffector* const affector = static_cast<SlDefinitionParticleAffector*>(m_affectors.m_ppData[i]);
		affector->Shutdown();
		affector->~SlDefinitionParticleAffector();
		g_SlParticleAllocator.m_pFree(affector);
	}
	if (m_instances.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_instances.m_ppData);
		m_instances.m_ppData = 0;
	}
	m_instances.m_uCount = 0;
	m_instances.m_uCapacity = 0;
	if (m_emitters.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_emitters.m_ppData);
		m_emitters.m_ppData = 0;
	}
	m_emitters.m_uCount = 0;
	m_emitters.m_uCapacity = 0;
	if (m_affectors.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(m_affectors.m_ppData);
		m_affectors.m_ppData = 0;
	}
	m_affectors.m_uCount = 0;
	m_affectors.m_uCapacity = 0;
}
