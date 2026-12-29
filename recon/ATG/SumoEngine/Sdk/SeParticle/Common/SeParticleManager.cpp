#include "SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SlRender/PcDx9/SlFrameProfile.h"
#include "SeParticleEmitter.h"
#include "SeParticleReference_Attributes.h"
#include "SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticleReference.h"
#include "SeParticleSystem.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlParticle/Common/SlParticle_Platform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMemoryManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeParticleManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlParticle/Common/SlParticle.h"
#include "SlParticle/Common/SlParticle_Platform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlParticle/Common/SePointerArray.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlHeapListSmbCombined.h"
#include "SlParticle/Common/SlParticleInitParams.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeTArray.h"
#include "SeParticleShaders.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include <windows.h>
#include <xmmintrin.h>

// The manager's lists: the active particle systems (under their own lock) and, applied at the
// frame's end under one lock each, the systems to flush and to reset, the style changes and the
// nodes to delete. A style whose vertex declaration changed is passed to every active system.
// Two semaphores hand the frame over between the render task and the synchronised update.
// Guessed: the semaphore names, what lock 3 guards (nothing here takes it).

class SeDefinitionParticleStyleNode;
class SlParticleStyle;

// The particle heap: the library's allocators work on it under a mutex and report to the debug
// heap when one was set at creation. The heap's three parts are separate cells of the image.

// the particle heap: a free-list over the block the manager binds at start-up.
extern "C" SlMemoryManager_FasterList g_SeParticleHeap("SeParticleHeap", false);  // 0x00AF00B0

namespace
{
	enum
	{
		kFlushLock = 0,
		kResetLock = 1,
		kStyleLock = 2,
		kDeletingLock = 4
	};

	// the arguments of the vertex declaration callback
	struct StyleCallbackArgs
	{
		void* m_pDeclaration;
		SeDefinitionParticleStyleNode* m_pStyle;
	};

	typedef void (*UpdateCallback)(SeInstanceParticleSystemNode* system);
}

SeParticleManager* SeParticleManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C0

// three zero vectors
SlSimdMath::SlVec g_SeParticleManager_ZeroVectors[3] = {
	SlSimdMath::SlVec::Zero(), SlSimdMath::SlVec::Zero(), SlSimdMath::SlVec::Zero() };  // 0x00BC3FC0
SlSemaphoreSlow g_SeParticleManager_UpdateDone;  // 0x00BC4000
SlSemaphoreSlow g_SeParticleManager_RenderingDone;  // 0x00BC400C

// the particle heap's lock and the debug heap told about its blocks (none until tracking starts)
struct SeParticleHeapLock
{
	SeParticleHeapLock() : m_pDebugHeap(0), m_bTrackHigh(false)
	{
	}

	SlMutex m_mutex; // +0x0
	SlDebugHeap<SlMutex>* m_pDebugHeap; // +0x1C
	bool m_bTrackHigh; // +0x20
};

SeParticleHeapLock g_SeParticleHeap_Lock;  // 0x00AF0108 (constructed at start-up)

unsigned int g_SeParticleManager_HeapSize = 0xC00000;  // 0x00BC18F0
unsigned int g_SeParticleManager_VertexBytes = 0x100000;  // 0x00BC18F4
unsigned int g_SeParticleManager_NumThreads = 1;  // 0x00BC18F8
int g_SeParticle_DoubleBuffered = 1;  // 0x00BC18FC

// Not in the original: the particles stepped on each display frame (SeParticleManager.h)
unsigned int g_SeParticle_FrameSim = 0;
unsigned int g_SeParticle_RenderFrame = 0;  // render thread (SeParticleSystemDrawInfo.h)

namespace
{
	unsigned int g_SeParticle_EndedUpdate = 0;    // the last 60 Hz tick whose systems the graph left alone were ended
	unsigned int g_SeParticle_FrameStepped = 0;   // this frame stepped them: its render waits, its end synchronises
	unsigned int g_SeParticle_FrameSteps = 0;     // the steps so far (an emitter's previous world is the last one's)
	unsigned int g_SeParticle_HavePlace = 0;      // the last step's place (a tick and the blend past it) is known
	unsigned int g_SeParticle_LastTick = 0;
	float g_SeParticle_LastAlpha = 0.0f;
}

void SeParticleEmitter_InterpolateFrame(unsigned int tick, float alpha);

// The display frame's step, 'alpha' of the way from tick 'tick - 1' to 'tick' (SeWindowManager_InterpolateRenderFrame):
// the world space emitters taken to that time, then the 60 Hz tick's update and its end (SeParticleManager::OnUpdate,
// the nodes' OnUpdate, OnPostUpdate) for the time since the last step. A system the graph updated in the last tick
// steps by its local step (the clock's, its speed, paused) times the share of a 60 Hz tick the frame moved on;
// one it left alone is ended once a 60 Hz tick, as the original ends every active system.
void SeParticleManager_Frame(unsigned int tick, float alpha)
{
	using namespace SlSimdMath;
	g_SeParticle_FrameStepped = 0;
	SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
	if (g_SeParticle_FrameSim == 0 || manager == 0)
	{
		g_SeParticle_HavePlace = 0;
		return;
	}
	// the time since the last step in ticks (the first: a 60 Hz tick; at most the clock's 0.066 s)
	const unsigned int perBase = SeTickRate::TicksPerBaseTick();
	float ticks = static_cast<float>(perBase);
	if (g_SeParticle_HavePlace != 0)
	{
		ticks = static_cast<float>(static_cast<int>(tick - g_SeParticle_LastTick)) + alpha - g_SeParticle_LastAlpha;
		ticks = ticks < 0.0f ? 0.0f : (ticks > static_cast<float>(4 * perBase) ? static_cast<float>(4 * perBase) : ticks);
	}
	g_SeParticle_HavePlace = 1;
	g_SeParticle_LastTick = tick;
	g_SeParticle_LastAlpha = alpha;
	// the clock's step covers its 60 Hz ticks (more than one catching up)
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const unsigned int clockSteps = clock != 0 && clock->m_frameSteps != 0 && clock->m_frameSteps != 0xFFFFFFFFu ? clock->m_frameSteps : 1u;
	const float share = ticks / static_cast<float>(perBase * clockSteps);
	SeParticleEmitter_InterpolateFrame(tick, alpha);
	++g_SeParticle_FrameSteps;
	// the containers' and spawns' random draws (from the frame counter) differ from step to step
	++g_SlFrameCounter;
	SlParticle::StartUpdate();
	// (once a 60 Hz tick: each end sends again the particles asked of such a system outright)
	const unsigned int endOthers = g_SeParticle_EndedUpdate != SeTickRate::g_slowUpdates ? 1u : 0u;
	g_SeParticle_EndedUpdate = SeTickRate::g_slowUpdates;
	const unsigned int bad = SeNodeBaseFlag_Suspended | SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion | SeNodeBaseFlag_NeedsToBeResolved;
	SlSceneLock_Get().Lock();  // (a thread loading adds emitters to the systems with it held)
	manager->m_activeLock.Lock();
	for (unsigned int i = 0; i < manager->m_activeSystems.GetSize(); ++i)
	{
		SeInstanceParticleSystemNode* const node = manager->m_activeSystems[i];
		SlInstanceParticleSystem* const system = node->m_pSystem;
		if (system == 0 || (node->m_nodeFlags & bad) != 0)
		{
			continue;
		}
		SeParticleSystemFrameState& state = SeParticleSystem_FrameState(node);
		if (state.m_frameSimTick != tick)
		{
			continue;
		}
		state.m_frameSimStep = node->GetLocalTimeStep() * share;
		state.m_frameSimWritten += state.m_frameSimStep;
		// each emitter spawns along its path since the last step
		for (unsigned int j = 0; j < system->m_emitters.m_uCount; ++j)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[j]);
			if (emitter->m_frameWorldStep + 1 == g_SeParticle_FrameSteps)
			{
				CopyMatrix(emitter->m_previousWorld, emitter->m_frameWorld);
			}
			else
			{
				// no step before this one (the system starts, or was left alone): no path, rather than a whole tick's
				// path over the frame's short step (its spawns' inherited speed would be up to a tick / step too fast)
				CopyMatrix(emitter->m_previousWorld, emitter->m_world);
			}
			CopyMatrix(emitter->m_frameWorld, emitter->m_world);
			emitter->m_frameWorldStep = g_SeParticle_FrameSteps;
			// the particles asked of it outright since the last step (SpawnFixedNumParticles: the machine gun's
			// tracers, asked at a tick): the update clears the count, so they are added after it (the last step's
			// own count was cleared at its end)
			emitter->m_frameFixedSpawn = emitter->m_spawnCount;
		}
		system->Update(state.m_frameSimStep);
		for (unsigned int j = 0; j < system->m_emitters.m_uCount; ++j)
		{
			SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[j]);
			SlParticleContainer* const container = emitter->m_pStyle;
			if (emitter->m_frameFixedSpawn != 0 && container != 0)
			{
				const unsigned int ratedCount = emitter->m_spawnCount;
				const unsigned int count = ratedCount + emitter->m_frameFixedSpawn;
				emitter->m_spawnCount = count < 0xFFFFu ? count : 0xFFFFu;
				emitter->m_frameFixedSpawn = 0;
				// the update gives a container its task only when it has particles or spawns (its emitters' counts
				// then): an empty one is given it here, or the spawn event would never be granted slots (the
				// buffers made for it given back at the next synchronised update, the gun's first tracer lost)
				const LONG index = g_SlParticle_BufferIndex.Get();
				const unsigned int had = container->m_buffers[index].m_count + container->m_buffers[index ^ 1].m_count + container->m_spawned;
				container->m_spawned += emitter->m_spawnCount - ratedCount;
				if (had == 0)
				{
					SlParticle_Platform::AddContainerUpdateTask(container);
				}
			}
		}
	}
	for (unsigned int i = 0; i < manager->m_activeSystems.GetSize(); ++i)
	{
		SeInstanceParticleSystemNode* const node = manager->m_activeSystems[i];
		SlInstanceParticleSystem* const system = node->m_pSystem;
		const SeParticleSystemFrameState* const state =
			system != 0 && (node->m_nodeFlags & bad) == 0 ? &SeParticleSystem_FrameState(node) : 0;
		if (state != 0 && state->m_frameSimTick == tick)
		{
			system->EndUpdate(state->m_frameSimStep);
			// the counts sent: what an emitter holds at the next step was asked of it outright (above)
			for (unsigned int j = 0; j < system->m_emitters.m_uCount; ++j)
			{
				static_cast<SlInstanceParticleEmitter*>(system->m_emitters.m_ppData[j])->m_spawnCount = 0;
			}
		}
		else if (endOthers != 0)
		{
			node->OnEndUpdate();
		}
	}
	manager->m_activeLock.Unlock();
	SlSceneLock_Get().Unlock();
	SlParticle_Platform::EndUpdate();
	SlParticle_Platform::StartRenderPrepare();
	manager->m_activeLock.Lock();
	for (unsigned int i = 0; i < manager->m_activeSystems.GetSize(); ++i)
	{
		manager->m_activeSystems[i]->RenderSystem();
	}
	manager->m_activeLock.Unlock();
	SlParticle_Platform::EndRenderPrepare();
	g_SeParticle_FrameStepped = 1;
}

// after the frame is built (SeApp::RunTickGroupFrame): the step's synchronised update, when the frame stepped
void SeParticleManager_FrameEnd()
{
	if (g_SeParticle_FrameStepped == 0 || SeParticleManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	g_SeParticle_FrameStepped = 0;
	SeParticleManager::ms_pSE_RTTI_SINGLETON->SynchronisedUpdate();
}

// the manager's primitive for this frame: the current one of two when double buffered
SlResPtr<SlPrimitive>& SeParticleManager::GetCurrentPrimitive(SlRenderContext&)
{
	if (g_SeParticle_DoubleBuffered != 0)
	{
		return m_primitives[m_currentBuffer];
	}
	return m_primitives[0];
}

void SeParticleManager::OnUpdate()
{
	if (g_SeParticle_FrameSim != 0)
	{
		// Not in the original: the frames step the particles (SeParticleManager_Frame); the nodes note the tick
		return;
	}
	SlParticle::StartUpdate();
}

// Render thread: the material registered and the manager told about the windows.
void SeParticleManager::RegisterMaterial_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeParticleMaterial_Data, g_SeParticleMaterial_Size,
		g_SeParticleMaterial_Data2, g_SeParticleMaterial_Size2);
	SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 1, this);
}

void SeParticleManager::OnPostUpdate()
{
	if (g_SeParticle_FrameSim != 0)
	{
		// Not in the original: SeParticleManager_Frame
		return;
	}
	m_activeLock.Lock();
	for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
	{
		m_activeSystems[i]->OnEndUpdate();
	}
	m_activeLock.Unlock();
	SlParticle_Platform::EndUpdate();
	SlParticle_Platform::StartRenderPrepare();
	m_activeLock.Lock();
	for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
	{
		m_activeSystems[i]->RenderSystem();
	}
	m_activeLock.Unlock();
	SlParticle_Platform::EndRenderPrepare();
}

void SeParticleManager::NotifyVertexDeclChanged(SeDefinitionParticleStyleNode* style)
{
	m_activeLock.Lock();
	for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
	{
		m_activeSystems[i]->OnStyleVertexDeclChanged(style);
	}
	m_activeLock.Unlock();
}

// Not in the original: the render thread's time waiting here, for the scheduler sweep (SeApp.cpp)
volatile __int64 g_SeParticleManager_renderStall;

__int64 SeParticleManager_RenderStall()
{
	return InterlockedCompareExchange64(&g_SeParticleManager_renderStall, 0, 0);
}

unsigned int SeParticleManager_RenderWaiting()
{
	return InterlockedExchangeAdd(&g_SeParticleManager_UpdateDone.m_count, 0) < 0 ? 1u : 0u;
}

void SeParticleManager::RenderTaskOnRender(SlRenderContext&, void*)
{
	LARGE_INTEGER start;
	QueryPerformanceCounter(&start);
	g_SeParticleManager_UpdateDone.Wait();
	LARGE_INTEGER end;
	QueryPerformanceCounter(&end);
	InterlockedExchangeAdd64(&g_SeParticleManager_renderStall, end.QuadPart - start.QuadPart);
	SlFrameProfile_AddParticleWait(end.QuadPart - start.QuadPart);
}

// Not from the original game: data, when given, says the frame did not step the particles (OnRender: no
// synchronised update follows it). Its draw infos are cleared and the buffers swapped as usual, so the next frame
// builds its vertices again from the containers' read buffer, but the synchronised update is not told: it waits for
// a frame that stepped them.
void SeParticleManager::OnRenderingComplete(SlRenderContext& context, void* data)
{
	const unsigned int renderOnly = data != 0 ? *static_cast<const unsigned int*>(data) : 0;
	m_activeLock.Lock();
	for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
	{
		SeInstanceParticleSystemNode* const system = m_activeSystems[i];
		if ((system->m_nodeFlags & (SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion)) == 0)
		{
			system->OnRenderingComplete(context);
		}
		else
		{
			SlDebugPrintf(SlDebugLevel_Warning, "The Particle System Is Being moved to limbolist or has been deleted, check the main thread to see if its trying to remove this node from the ActiveParticleList %08x (%s)", system, system->GetName());
		}
	}
	m_activeLock.Unlock();
	++g_SeParticle_RenderFrame;
	m_currentBuffer ^= 1;
	m_usedVertices = 0;
	m_usedIndices = 0;
	if (renderOnly == 0)
	{
		g_SeParticleManager_RenderingDone.Signal();
	}
}

void SeParticleManager::ClearActiveSystems()
{
	m_activeLock.Lock();
	m_activeSystems.FreeStorage();
	m_activeLock.Unlock();
}

int SeParticleStyleChangeList::Grow()
{
	if (m_uGrowBy != 0)
	{
		SeParticleStyleChange* const grown = static_cast<SeParticleStyleChange*>(g_SlParticleAllocator.m_pAllocLow((m_uCapacity +
			m_uGrowBy) * sizeof(SeParticleStyleChange), 16));
		if (grown != 0)
		{
			if (m_pData != 0)
			{
				memcpy(grown, m_pData, m_uCapacity * sizeof(SeParticleStyleChange));
				if (m_pData != 0)
				{
					g_SlParticleAllocator.m_pFree(m_pData);
				}
			}
			m_uCapacity += m_uGrowBy;
			m_pData = grown;
			return 1;
		}
	}
	return 0;
}

// the first sort word puts far before near (or near before far for the second pass)
void SeParticleSystemSceneTask::GatherRenderables(SlRenderContext& context, unsigned int, unsigned int reverse, SlSceneSortList* list)
{
	SlSimdMath::SlVector4 position;
	SlSimdMath::TransformPoint(SlSimdMath::SlVec(m_cullSphere.m_sphere), SlSimdMath::SlMat(context.m_view)).Store(position);
	SlSceneSortEntry* const entry = list->Add();
	if (entry == 0)
	{
		return;
	}
	const float depth = -position.Z();
	const int layer = static_cast<SeInstanceParticleSystemNode*>(m_pNode.Get())->GetLayer();
	const float key = reverse == 0 ? (depth + 1000000.0f) : (1000000.0f - depth);
	entry->m_depthKey = key;
	entry->m_key[1] = layer - 21;
	entry->m_pEntity = this;
	entry->m_data = 0xFFFFFFFF;
}

void SeParticleReferenceSceneTask::GatherRenderables(SlRenderContext& context, unsigned int, unsigned int opaque, SlSceneSortList* list)
{
	SeInstanceParticleReferenceNode* const node = static_cast<SeInstanceParticleReferenceNode*>(m_pNode.Get());
	if (node == 0 || node->GetDefinitionPtr() == 0
		|| static_cast<SeDefinitionParticleReferenceNode*>(node->m_pDefinition.Get())->m_referenceSystem.Get() == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 position;
	SlSimdMath::TransformPoint(SlSimdMath::SlVec(m_cullSphere.m_sphere), SlSimdMath::SlMat(context.m_view)).Store(position);
	SlSceneSortEntry* const entry = list->Add();
	if (entry == 0)
	{
		return;
	}
	const unsigned long long key = SlSceneSortEntry::MakeKey(opaque, node->GetLayer() - 149, -position.Z());
	entry->m_key[0] = static_cast<unsigned int>(key);
	entry->m_key[1] = static_cast<unsigned int>(key >> 32);
	entry->m_pEntity = this;
	entry->m_data = 0xFFFFFFFF;
}

void SeParticleManager::OnSeCallback(SeCallback kind, void* args)
{
	if (kind == SeCallback_PostRender)
	{
		NotifyVertexDeclChanged(static_cast<StyleCallbackArgs*>(args)->m_pStyle);
	}
}

void SeParticleManager::RemoveActiveParticleSystem(SeInstanceParticleSystemNode* system)
{
	if (system == 0)
	{
		return;
	}
	m_activeLock.Lock();
	if (m_activeSystems.GetSize() == 0 || m_activeSystems.m_ppItems != 0)
	{
		for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
		{
			if (m_activeSystems[i] == system)
			{
				m_activeSystems.RemoveAtSwap(i);
				m_activeLock.Unlock();
				return;
			}
		}
	}
	m_activeLock.Unlock();
}

void SeParticleManager::AddActiveParticleSystem(SeInstanceParticleSystemNode* system)
{
	if (system == 0)
	{
		return;
	}
	m_activeLock.Lock();
	if (m_activeSystems.Find(system) != 0)
	{
		SlDebugPrintf(SlDebugLevel_Error, "Particle System Added Twice - ActivatedTwice ?");
		m_activeLock.Unlock();
		return;
	}
	m_activeSystems.Add(system);
	m_activeLock.Unlock();
}

void SeParticleStyleChangeList::Reserve(unsigned int capacity)
{
	if (m_uCapacity < capacity)
	{
		if (m_pData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pData);
			m_pData = 0;
		}
		m_uCount = 0;
		m_uCapacity = 0;
		SeParticleStyleChange* const data = static_cast<SeParticleStyleChange*>(g_SlParticleAllocator.m_pAllocLow(capacity * sizeof(SeParticleStyleChange), 16));
		m_pData = data;
		if (m_pData != 0)
		{
			m_uCapacity = capacity;
		}
		m_uCount = 0;
	}
}

int SeParticleManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	SeApp::ms_pSingleton->AddCallback(this, 4);
	SeApp::ms_pSingleton->AddCallback(this, 3);
	SeApp::ms_pSingleton->AddCallback(this, 5);
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[0].PushBack(this);
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_managerLists[1].PushBack(this);
	m_currentBuffer = 0;
	m_tPlatform.OnOpen();
	g_SeParticleManager_UpdateDone.Create(1, 0);
	g_SeParticleManager_RenderingDone.Create(1, 1);
	return SeManagerBase::OnOpen();
}

void SeParticleManager::OnClose()
{
	SeManagerBase::OnClose();
}

void SeParticleManager::AddFlushSystemTask(SlInstanceParticleSystem* system)
{
	m_locks[kFlushLock].Lock();
	if (system != 0 && m_flushSystems.Find(system) == -1)
	{
		m_flushSystems.Add(system);
	}
	m_locks[kFlushLock].Unlock();
}

void SeParticleManager::ResetSystem(SlInstanceParticleSystem* system)
{
	m_locks[kResetLock].Lock();
	if (system != 0 && m_resetSystems.Find(system) == -1)
	{
		m_resetSystems.Add(system);
	}
	m_locks[kResetLock].Unlock();
}

void SeParticleManager::AddStyleChange(SeGraphNode* systemNode, SeDefinitionParticleEmitterNode* emitter, SlParticleStyle* style)
{
	SlMutex& lock = m_locks[kStyleLock];
	lock.Lock();
	if (systemNode == 0)
	{
		lock.Unlock();
		return;
	}
	for (unsigned int i = 0; i < m_styleChanges.m_uCount; ++i)
	{
		if (m_styleChanges.m_pData[i].m_pEmitter == emitter)
		{
			lock.Unlock();
			return;
		}
	}
	if (m_styleChanges.m_uCapacity <= m_styleChanges.m_uCount)
	{
		m_styleChanges.Grow();
	}
	if (m_styleChanges.m_uCount < m_styleChanges.m_uCapacity)
	{
		SeParticleStyleChange& change = m_styleChanges.m_pData[m_styleChanges.m_uCount];
		change.m_pSystemNode = systemNode;
		change.m_pEmitter = emitter;
		change.m_pStyle = style;
		++m_styleChanges.m_uCount;
	}
	lock.Unlock();
}

// Not in the original: a system freed between being queued and the next synchronised update was flushed or reset
// there after it was gone.
void SeParticleManager::ForgetSystem(SlInstanceParticleSystem* system)
{
	m_locks[kFlushLock].Lock();
	if (m_flushSystems.Find(system) != -1)
	{
		m_flushSystems.Remove(system);
	}
	m_locks[kFlushLock].Unlock();
	m_locks[kResetLock].Lock();
	if (m_resetSystems.Find(system) != -1)
	{
		m_resetSystems.Remove(system);
	}
	m_locks[kResetLock].Unlock();
}

// Not in the original: the same for a queued style change's system or emitter definition
void SeParticleManager::ForgetStyleChanges(const SeNodeBase* node)
{
	m_locks[kStyleLock].Lock();
	for (unsigned int i = 0; i < m_styleChanges.m_uCount; )
	{
		const SeParticleStyleChange& change = m_styleChanges.m_pData[i];
		if (static_cast<const SeNodeBase*>(change.m_pSystemNode) == node || static_cast<const SeNodeBase*>(change.m_pEmitter) == node)
		{
			--m_styleChanges.m_uCount;
			m_styleChanges.m_pData[i] = m_styleChanges.m_pData[m_styleChanges.m_uCount];
		}
		else
		{
			++i;
		}
	}
	m_locks[kStyleLock].Unlock();
}

// Render thread: the opposite of RegisterMaterial_Task and CreateResources_Task.
void SeParticleManager::DestroyResources_Task(SlRenderContext& context, void*)
{
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeParticleMaterial_Data, g_SeParticleMaterial_Size,
		g_SeParticleMaterial_Data2, g_SeParticleMaterial_Size2);
	m_vertexDecl = SlResPtr<SlVertexDeclaration>();
	m_material = SlResPtr<SlMaterial2>();
	SeWindowManager::ms_pSE_RTTI_SINGLETON->RemoveWindowCallback(context, 1, this);
}

void SeParticleManager::AddDeletingNode(const SePtr<SeNodeBase>& node)
{
	SlMutex& lock = m_locks[kDeletingLock];
	lock.Lock();
	SeNodeBase* const added = node.Get();
	if (added != 0)
	{
		SeNodeRefArray& nodes = m_deletingNodes;
		unsigned int i = 0;
		for (; i < static_cast<unsigned int>(InterlockedExchangeAdd(&nodes.m_count, 0)); ++i)
		{
			if (nodes.m_ppItems[i] == added)
			{
				break;
			}
		}
		if (i == static_cast<unsigned int>(InterlockedExchangeAdd(&nodes.m_count, 0)) || nodes.m_ppItems[i] == 0)
		{
			const SePtr<SeNodeBase> keep(node.Get());
			nodes.PushBack(keep.Get());
		}
	}
	lock.Unlock();
}

void SeParticleManager::OnRender()
{
	// Not in the original game: only a frame that stepped the particles (SeParticleManager_Frame) has a synchronised
	// update to wait for (the loop run as the original's, closing: a frame that followed an update)
	if (g_SeParticle_FrameSim != 0 ? g_SeParticle_FrameStepped != 0 : SeTickRate::g_renderOnlyFrame == 0)
	{
		SlRenderer::AddRenderTask(this, &SeParticleManager::RenderTaskOnRender, 0, 0);
	}
	SlParticle_Platform::StartRender();
}

void SeParticleManager::OnPostOnRenderTraversal()
{
	SlParticle_Platform::EndRender();
}

void SeParticleManager::OnPostRenderDisplayLists()
{
	if (g_SeParticle_FrameSim != 0 ? g_SeParticle_FrameStepped != 0 : SeTickRate::g_renderOnlyFrame == 0)
	{
		SlRenderer::AddRenderTask(this, &SeParticleManager::OnRenderingComplete, 0, 0);
	}
	else
	{
		// Not from the original game: see OnRenderingComplete
		const unsigned int renderOnly = 1;
		SlRenderer::AddRenderTask(this, &SeParticleManager::OnRenderingComplete, &renderOnly, sizeof(renderOnly));
	}
}

void SeParticleManager::OnEmitterSystemFound(SeGraphNode*)
{
}

void SeParticleManager::DoFrameEndThreadSafeJobs()
{
	// not in the original: a thread loading adds emitters to the systems with the scene's lock held (SlSceneLock.h)
	const SlMutexLock scene(SlSceneLock_Get());
	if (m_flushSystems.m_uCount != 0)
	{
		m_locks[kFlushLock].Lock();
		for (unsigned int i = 0; i < m_flushSystems.m_uCount; ++i)
		{
			static_cast<SlInstanceParticleSystem*>(m_flushSystems.m_ppData[i])->FlushAndRebuildContainers();
		}
		m_flushSystems.m_uCount = 0;
		m_locks[kFlushLock].Unlock();
	}
	if (m_styleChanges.m_uCount != 0)
	{
		m_locks[kStyleLock].Lock();
		for (unsigned int i = 0; i < m_styleChanges.m_uCount; ++i)
		{
			const SeParticleStyleChange& change = m_styleChanges.m_pData[i];
			SlDefinitionParticleSystem* const system = static_cast<SeDefinitionParticleSystemNode*>(change.m_pSystemNode)->m_pSystem;
			SlDefinitionParticleEmitter* const emitter = change.m_pEmitter->m_pEmitter;
			SlParticleStyle* const style = change.m_pStyle;
			if (system != 0 && emitter != 0)
			{
				emitter->m_pStyle = style;
				for (unsigned int j = 0; j < system->m_instances.m_uCount; ++j)
				{
					static_cast<SlInstanceParticleSystem*>(system->m_instances.m_ppData[j])->FlushAndRebuildContainers();
				}
			}
		}
		m_styleChanges.m_uCount = 0;
		m_locks[kStyleLock].Unlock();
	}
	if (m_resetSystems.m_uCount != 0)
	{
		m_locks[kResetLock].Lock();
		for (unsigned int i = 0; i < m_resetSystems.m_uCount; ++i)
		{
			static_cast<SlInstanceParticleSystem*>(m_resetSystems.m_ppData[i])->ResetParticles();
		}
		m_resetSystems.m_uCount = 0;
		m_locks[kResetLock].Unlock();
	}
	if (InterlockedExchangeAdd(&m_deletingNodes.m_count, 0) != 0)
	{
		m_locks[kDeletingLock].Lock();
		for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_deletingNodes.m_count, 0)); ++i)
		{
			static_cast<SeGraphNode*>(m_deletingNodes.m_ppItems[i])->RemoveFromGraph(1);
			SeNodeRelease::Release(m_deletingNodes.m_ppItems[i]);
		}
		m_deletingNodes.Destroy();
		m_locks[kDeletingLock].Unlock();
	}
}

void SeParticleManager::OnSynchronisedUpdate()
{
	if (g_SeParticle_FrameSim != 0)
	{
		// Not in the original: SeParticleManager_FrameEnd
		return;
	}
	SynchronisedUpdate();
}

void SeParticleManager::SynchronisedUpdate()
{
	SlParticle_Platform::WaitForUpdateFrameEnd();
	g_SeParticleManager_RenderingDone.Wait();
	m_activeLock.Lock();
	for (unsigned int i = 0; i < m_activeSystems.GetSize(); ++i)
	{
		SeInstanceParticleSystemNode* const system = m_activeSystems[i];
		if ((system->m_nodeFlags & (SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion)) == 0)
		{
			const unsigned int count = m_updateCallbacks.m_uCount;
			for (unsigned int j = 0; j < count; ++j)
			{
				reinterpret_cast<UpdateCallback>(m_updateCallbacks.m_ppData[j])(system);
			}
			system->TickContainers();
			// not in the original: the buffers swapped below hold the frame steps so far (SeParticleSystem_SteppedTime)
			if (g_SeParticle_FrameSim != 0)
			{
				SeParticleSystemFrameState& state = SeParticleSystem_FrameState(system);
				state.m_frameSimRead = state.m_frameSimWritten;
			}
		}
	}
	m_activeLock.Unlock();
	SlParticle::EndFrame();
	DoFrameEndThreadSafeJobs();
	g_SeParticleManager_UpdateDone.Signal();
}

SeParticleManager::SeParticleManager()
	: m_tPlatform(this)
{
	m_vertexDecl.Reset();
	SetUidName("SeParticleManager", 1);
	m_paramsScale = 1.0f;
	m_maxClipParticleDisabled = 0;
}

SE_RTTI* SeParticleManager::GetSE_RTTI() const  // 0x0051B310
{
	return &SeParticleManager::m_SE_RTTI;
}

SE_RTTI* SeParticleManager::GetSE_RTTIPtr() const
{
	return &SeParticleManager::m_SE_RTTI;
}

SeManagerBase* SeParticleManager::GetManager() const  // 0x0051B320
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeParticleManager::GetManagerListVisible()  // 0x0051B340
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeParticleManager::GetMetaFileSerialise() const  // 0x0051B350
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeParticleManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0051B360
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeParticleManager::~SeParticleManager()
{
}

void SeParticleManager::OnDeleteObjects()
{
	m_flushSystems.m_uCount = 0;
	m_resetSystems.m_uCount = 0;
	m_styleChanges.m_uCount = 0;
	SlRenderer::AddRenderTask(this, &SeParticleManager::DestroyResources_Task, 0, 0);
	SeManagerBase::OnDeleteObjects();
	g_SlParticle_RenderSystems.~SePointerArray();
	SlParticle_Platform::Shutdown();
}

void* SeParticleHeap_Alloc(unsigned int size, unsigned int alignment)
{
	g_SeParticleHeap_Lock.m_mutex.Lock();
	void* const memory = g_SeParticleHeap.AlignLow(size, alignment);
	g_SeParticleHeap_Lock.m_mutex.Unlock();
	if (g_SeParticleHeap_Lock.m_pDebugHeap != 0)
	{
		g_SeParticleHeap_Lock.m_pDebugHeap->AddAllocation(memory, size, g_SeParticleHeap_Lock.m_bTrackHigh);
	}
	return memory;
}

void* SeParticleHeap_AllocHigh(unsigned int size, unsigned int alignment)
{
	g_SeParticleHeap_Lock.m_mutex.Lock();
	void* const memory = g_SeParticleHeap.AlignHigh(size, alignment);
	g_SeParticleHeap_Lock.m_mutex.Unlock();
	if (g_SeParticleHeap_Lock.m_pDebugHeap != 0)
	{
		g_SeParticleHeap_Lock.m_pDebugHeap->AddAllocation(memory, size, g_SeParticleHeap_Lock.m_bTrackHigh);
	}
	return memory;
}

void SeParticleHeap_Free(void* memory)
{
	g_SeParticleHeap_Lock.m_mutex.Lock();
	g_SeParticleHeap.Free(memory);
	g_SeParticleHeap_Lock.m_mutex.Unlock();
	if (g_SeParticleHeap_Lock.m_pDebugHeap != 0)
	{
		g_SeParticleHeap_Lock.m_pDebugHeap->RemoveAllocation(memory);
	}
}

// Render thread: the billboard vertex declaration and material, and the primitive of quads that
// fills the configured bytes (one for each buffer when double buffered).
void SeParticleManager::CreateResources_Task(SlRenderContext& context, void*)
{
	m_vertexDecl = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_vertexDecl->SetNumElements(context, 4);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 16, SlVertexElementType_Half, 4, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 24, SlVertexElementType_Half, 4, SlVertexElementUsage_TexCoord, 1);
	m_vertexDecl->Create(context);
	m_material = SlMaterial2_Allocate();
	m_material->Instance(context, SlStringIdHash<33>::Calc("separticle_gpubillboard.material", kFnvOffsetBasis));
	const SlResPtr<SlVertexDeclaration> declaration = m_vertexDecl;
	m_usedVertices = 0;
	m_vertexCapacity = 0;
	m_usedIndices = 0;
	m_indexCapacity = 0;
	m_currentBuffer = 0;
	unsigned int quads = g_SeParticleManager_VertexBytes / (declaration->GetStreamStride(0) * 4);
	if (g_SeParticle_DoubleBuffered != 0)
	{
		quads >>= 1;
	}
	if (quads >= declaration->GetStreamStride(0) * 4)
	{
		SlResPtr<SlVertexStream> vertices;
		SlResPtr<SlIndexStream> indices;
		SlVertexStreamCreationParams vertexParams;
		vertexParams.vertexCount = quads * 4;
		vertexParams.stride = declaration->GetStreamStride(0);
		vertexParams.noOverwrite = 1;
		vertices = SlVertexStream_Create();
		vertices->Create(context, &vertexParams);
		SlIndexStreamCreationParams indexParams;
		indexParams.indexCount = quads * 6;
		indexParams.noOverwrite = 1;
		indices = SlIndexStream_Create();
		indices->Create(context, &indexParams);
		SlPrimitiveCreationParams params;
		params.m_type = SlPrimitiveType_TriangleList;
		params.m_vertexCount = vertexParams.vertexCount;
		params.m_indexCount = indexParams.indexCount;
		params.m_material = SlResPtr<SlMaterial2>();
		params.m_declaration = declaration;
		params.m_indices = indices;
		params.m_streams[0] = vertices;
		m_primitives[0] = SlPrimitive_Create();
		m_primitives[0]->Create(context, &params);
		if (g_SeParticle_DoubleBuffered != 0)
		{
			vertices = SlVertexStream_Create();
			vertices->Create(context, &vertexParams);
			indices = SlIndexStream_Create();
			indices->Create(context, &indexParams);
			params.m_indices = indices;
			params.m_streams[0] = vertices;
			m_primitives[1] = SlPrimitive_Create();
			m_primitives[1]->Create(context, &params);
		}
		m_usedVertices = 0;
		m_vertexCapacity = vertexParams.vertexCount;
		m_usedIndices = 0;
		m_indexCapacity = indexParams.indexCount;
	}
}

int SeParticleManager::OnCreateObjects()
{
	const unsigned int heapSize = g_SeParticleManager_HeapSize;
	SlParticleInitParams params = { 0, 0, 0, 0 };
	void* const memory = SeSceneGraphCache_v2::AllocHigh(heapSize, 16);
	g_SeParticleHeap_Lock.m_pDebugHeap = SeMemoryManager::ms_ptDebugMemory;
	if (SeMemoryManager::ms_ptDebugMemory != 0)
	{
		SeMemoryManager::ms_ptDebugMemory->RegisterMemoryManager(&g_SeParticleHeap);
	}
	g_SeParticleHeap.Bind(memory, heapSize);
	SlAllocator::HeapAllocator allocators;
	params.m_pAllocators = &allocators;
	allocators.m_pAllocHigh = SeParticleHeap_AllocHigh;
	allocators.m_pAllocLow = SeParticleHeap_Alloc;
	allocators.m_pFree = SeParticleHeap_Free;
	params.m_numThreads = g_SeParticleManager_NumThreads;
	params.m_taskCapacity = 2048;
	m_tPlatform.PlatformInit(params);
	SlParticle::Init(params);
	m_flushSystems.Reserve(128);
	m_flushSystems.m_uGrowBy = 128;
	m_resetSystems.Reserve(512);
	m_resetSystems.m_uGrowBy = 128;
	m_styleChanges.Reserve(256);
	m_styleChanges.m_uGrowBy = 128;
	m_vertexDecl = SlResPtr<SlVertexDeclaration>();
	m_material = SlResPtr<SlMaterial2>();
	SlRenderer::AddRenderTask(this, &SeParticleManager::RegisterMaterial_Task, 0, 0);
	SlRenderer::AddRenderTask(this, &SeParticleManager::CreateResources_Task, 0, 0);
	return SeManagerBase::OnCreateObjects();
}
