#include "SlMemory/Common/SlMemory.h"
#include "SlParticleAffectorClasses.h"

#include "SlParticleContainer.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <windows.h>
#include <string.h>
#include <new>
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlParticle/Common/SlParticleEmitter.h"

#include "SlParticleStyle.h"
#include "SlParticle_Platform.h"
#include "SlInterlockedS32.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticle/Common/SlParticle.h"

namespace
{
	const float kBoundsEmptyMin = 10000000.0f;              // an empty box's minimum and maximum, splatted
	const float kBoundsEmptyMax = -10000000.0f;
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
	SePointerArray& containers = m_containers;
	for (unsigned int i = 0; i < containers.m_uCount; ++i)
	{
		static_cast<SlParticleContainer*>(containers.m_ppData[i])->Shutdown();
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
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
	if (containers.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(containers.m_ppData);
		containers.m_ppData = 0;
	}
	containers.m_uCount = 0;
	containers.m_uCapacity = 0;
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
	SePointerArray& containers = m_containers;
	for (unsigned int i = 0; i < containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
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
	SePointerArray& emitters = m_emitters;
	for (unsigned int i = 0; i < emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(emitters.m_ppData[i]);
		if (emitter->m_spawnCount != 0)
		{
			emitter->m_pStyle->AllocateBuffers();
		}
		static_cast<SlInstanceParticleEmitter*>(emitters.m_ppData[i])->SendSpawnEvent(dt);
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
	void** const data = static_cast<void**>(g_SlParticleAllocator.m_pAllocLow(capacity * 4, 0x10));
	m_ppData = data;
	if (m_ppData != 0)
	{
		memset(m_ppData, 0, capacity * 4);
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
	m_instances.Reserve(0x10);
	m_instances.m_uGrowBy = 0x10;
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
	HANDLE& semaphore = m_semaphore.m_hSemaphore;
	if (semaphore == INVALID_HANDLE_VALUE)
	{
		semaphore = CreateSemaphoreA(0, 0, 1000, 0);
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
	SePointerArray& containers = m_containers;
	const unsigned int containerCount = containers.m_uCount;
	if (containerCount != 0)
	{
		for (unsigned int i = 0; i < containerCount; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
			if (container->m_pStyle == style)
			{
				return container;
			}
		}
	}
	SlParticleContainer* container = 0;
	if (style->m_type == 0)
	{
		void* const memory = g_SlParticleAllocator.m_pAllocLow(0x170, 0x10);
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
			containers.Add(container);
		}
	}
	return container;
}

// a new instance of the system, listed; with its emitters and affectors made when asked
SlInstanceParticleSystem* SlDefinitionParticleSystem::CreateAddInstance(unsigned int withChildren)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(0xE0, 0x10);
	SlInstanceParticleSystem* instance = 0;
	if (memory == 0 || (instance = new (memory) SlInstanceParticleSystem()) == 0)
	{
		return instance;
	}
	instance->Init(this);
	m_instances.Add(instance);
	if (withChildren != 0)
	{
		const SePointerArray& emitters = m_emitters;
		for (unsigned int i = 0; i < emitters.m_uCount; ++i)
		{
			static_cast<SlDefinitionParticleEmitter*>(emitters.m_ppData[i])->CreateInstance(instance);
		}
		const SePointerArray& affectors = m_affectors;
		for (unsigned int i = 0; i < affectors.m_uCount; ++i)
		{
			static_cast<SlDefinitionParticleAffector*>(affectors.m_ppData[i])->Instance(instance);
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
	SePointerArray& containers = m_containers;
	for (unsigned int i = 0; i < containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
		container->Shutdown();
		if (container != 0)
		{
			container->~SlParticleContainer();
			g_SlParticleAllocator.m_pFree(container);
		}
	}
	containers.m_uCount = 0;
	SePointerArray& emitters = m_emitters;
	for (unsigned int i = 0; i < emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(emitters.m_ppData[i]);
		if (emitter != 0 && emitter->m_pDefinition != 0)
		{
			SlParticleStyle* const style = emitter->m_pDefinition->m_pStyle;
			if (style != 0)
			{
				SlParticleContainer* const container = RegisterParticleStyle(style);
				emitter->m_pStyle = container;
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
	const LONG buffer = g_SlParticle_BufferIndex.Get();
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMin)).Store(m_bounds[static_cast<unsigned int>(buffer)].m_min);
	SlSimdMath::SlVec(_mm_load1_ps(&kBoundsEmptyMax)).Store(m_bounds[static_cast<unsigned int>(buffer)].m_max);
	if (m_bActive == 0)
	{
		return;
	}
	g_SlParticle_RenderSystems.Add(this);
	SePointerArray& containers = m_containers;
	for (unsigned int i = 0; i < containers.m_uCount; ++i)
	{
		static_cast<SlParticleContainer*>(containers.m_ppData[i])->ClearCaches();
		static_cast<SlParticleContainer*>(containers.m_ppData[i])->Update(dt);
	}
	SePointerArray& emitters = m_emitters;
	for (unsigned int i = 0; i < emitters.m_uCount; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(emitters.m_ppData[i]);
		emitter->Update(dt);
		SlParticleContainer* const container = emitter->m_pStyle;
		if (container != 0)
		{
			container->m_spawned += emitter->m_spawnCount;
		}
	}
	SePointerArray& affectors = m_affectors;
	for (unsigned int i = 0; i < affectors.m_uCount; ++i)
	{
		SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[i]);
		affector->m_containers.m_uCount = 0;
		affector->Update(dt);
	}
	if (affectors.m_uCount != 0)
	{
		for (unsigned int i = 0; i < containers.m_uCount; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
			if (static_cast<int>(container->m_buffers[g_SlParticle_BufferIndex.Get()].m_count) != 0 && static_cast<SlParticleContainer*>(containers.m_ppData[i])->m_pStyle != 0)
			{
				for (unsigned int j = 0; j < affectors.m_uCount; ++j)
				{
					SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j]);
					if ((static_cast<SlParticleContainer*>(containers.m_ppData[i])->m_pStyle->m_affectorMask & (1u << affector->m_pDefinition->m_styleBit)) != 0 && affector->m_enabled != 0 && affector->m_strength != 0.0f)
					{
						container->AddAffectorTask(affector);
					}
				}
			}
		}
		for (unsigned int j = 0; j < affectors.m_uCount; ++j)
		{
			SlInstanceParticleAffector* const affector = static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j]);
			if (affector->m_enabled == 0 || affector->m_strength == 0.0f)
			{
				continue;
			}
			for (unsigned int i = 0; i < containers.m_uCount; ++i)
			{
				if (static_cast<int>(static_cast<SlParticleContainer*>(containers.m_ppData[i])->m_buffers[g_SlParticle_BufferIndex.Get()].m_count) == 0)
				{
					continue;
				}
				SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
				const SlParticleStyle* const style = container->m_pStyle;
				if (style != 0 && (style->m_affectorMask & (1u << static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j])->m_pDefinition->m_styleBit)) != 0 && static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j])->m_enabled != 0 && static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j])->m_strength != 0.0f)
				{
					static_cast<SlInstanceParticleAffector*>(affectors.m_ppData[j])->m_containers.Add(container);
				}
			}
		}
	}
	for (unsigned int i = 0; i < containers.m_uCount; ++i)
	{
		SlParticleContainer* const container = static_cast<SlParticleContainer*>(containers.m_ppData[i]);
		g_SlParticle_BufferIndex.Get();
		const int live = static_cast<int>(container->m_buffers[g_SlParticle_BufferIndex.Get()].m_count);
		const LONG other = g_SlParticle_BufferIndex.Get() ^ 1;
		if (static_cast<int>(container->m_buffers[other].m_count) + static_cast<int>(container->m_spawned) + live != 0)
		{
			SlParticle_Platform::AddContainerUpdateTask(container);
		}
	}
}

// the instances shut down and freed, then the emitter and affector definitions, and the arrays
void SlDefinitionParticleSystem::Shutdown()
{
	SePointerArray& instances = m_instances;
	for (unsigned int i = 0; i < instances.m_uCount; ++i)
	{
		SlInstanceParticleSystem* const instance = static_cast<SlInstanceParticleSystem*>(instances.m_ppData[i]);
		instance->Shutdown();
		if (instance != 0)
		{
			instance->~SlInstanceParticleSystem();
			g_SlParticleAllocator.m_pFree(instance);
		}
	}
	SePointerArray& emitters = m_emitters;
	for (unsigned int i = 0; i < emitters.m_uCount; ++i)
	{
		SlDefinitionParticleEmitter* const emitter = static_cast<SlDefinitionParticleEmitter*>(emitters.m_ppData[i]);
		emitter->Shutdown();
		if (emitter != 0)
		{
			g_SlParticleAllocator.m_pFree(emitter);
		}
	}
	SePointerArray& affectors = m_affectors;
	for (unsigned int i = 0; i < affectors.m_uCount; ++i)
	{
		SlDefinitionParticleAffector* const affector = static_cast<SlDefinitionParticleAffector*>(affectors.m_ppData[i]);
		affector->Shutdown();
		affector->~SlDefinitionParticleAffector();
		g_SlParticleAllocator.m_pFree(affector);
	}
	if (instances.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(instances.m_ppData);
		instances.m_ppData = 0;
	}
	instances.m_uCount = 0;
	instances.m_uCapacity = 0;
	if (emitters.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(emitters.m_ppData);
		emitters.m_ppData = 0;
	}
	emitters.m_uCount = 0;
	emitters.m_uCapacity = 0;
	if (affectors.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(affectors.m_ppData);
		affectors.m_ppData = 0;
	}
	affectors.m_uCount = 0;
	affectors.m_uCapacity = 0;
}
