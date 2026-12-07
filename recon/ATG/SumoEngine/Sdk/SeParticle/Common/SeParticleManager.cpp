#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMemoryManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeParticleManager.h"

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
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlHeapListSmbCombined.h"
#include "SlParticle/Common/SlParticleInitParams.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlVertexElement.h"
#include <windows.h>
#include <xmmintrin.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoEngine/Sdk/SeParticle/Common/SeParticleShaders.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlPrimitiveType.h"

// The manager's lists: the active particle systems (under their own lock) and, applied at the
// frame's end under one lock each, the systems to flush and to reset, the style changes and the
// nodes to delete. A style whose vertex declaration changed is passed to every active system.
// Two semaphores hand the frame over between the render task and the synchronised update.
// ResetSystem is AddResetSystemTask.
// Guessed: the semaphore names, what lock 3 guards (nothing here takes it).

class SeDefinitionParticleStyleNode;
class SlParticleStyle;

SeParticleManager* SeParticleManager::ms_pSE_RTTI_SINGLETON;      // 0x00E9A3C0

// three zero vectors (nothing reconstructed reads them)
SlSimdMath::SlVec g_SeParticleManager_ZeroVectors[3] = {
	SlSimdMath::SlVec::Zero(), SlSimdMath::SlVec::Zero(), SlSimdMath::SlVec::Zero() };  // 0x00BC3FC0
SlSemaphoreSlow g_SeParticleManager_UpdateDone;                           // 0x00BC4000
SlSemaphoreSlow g_SeParticleManager_RenderingDone;                        // 0x00BC400C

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

// The particle heap: the library's allocators work on it under a mutex and report to the debug
// heap when one was set at creation. The heap's three parts are separate cells of the image.
// __stdcall: the original pops its argument (ret 4)
void __stdcall SeRender_GetDefaultFlags(int* flags);          // 0x00529C00

// the particle heap's lock and the debug heap told about its blocks (none until tracking starts)
struct SeParticleHeapLock
{
	SeParticleHeapLock() : m_pDebugHeap(0), m_bTrackHigh(false)
	{
	}

	SlMutex m_mutex;                          // +0x0
	SlDebugHeap<SlMutex>* m_pDebugHeap;    // +0x1C
	bool m_bTrackHigh;                          // +0x20
};

// the particle heap: a free-list over the block the manager binds at start-up.
extern "C" SlMemoryManager_FasterList g_SeParticleHeap("SeParticleHeap", false);   // 0x00AF00B0
SeParticleHeapLock g_SeParticleHeap_Lock;                         // 0x00AF0108 (constructed at start-up)

unsigned int g_SeParticleManager_HeapSize = 0xC00000;               // 0x00BC18F0
unsigned int g_SeParticleManager_VertexBytes = 0x100000;            // 0x00BC18F4
unsigned int g_SeParticleManager_NumThreads = 1;                    // 0x00BC18F8
int g_SeParticle_DoubleBuffered = 1;                             // 0x00BC18FC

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

void SeParticleManager::RenderTaskOnRender(SlRenderContext&, void*)
{
	g_SeParticleManager_UpdateDone.Wait();
}

void SeParticleManager::OnRenderingComplete(SlRenderContext& context, void*)
{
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
	m_currentBuffer ^= 1;
	m_usedVertices = 0;
	m_usedIndices = 0;
	g_SeParticleManager_RenderingDone.Signal();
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
		SeParticleStyleChange* const grown = static_cast<SeParticleStyleChange*>(g_SlParticleAllocator.m_pAllocLow((m_uCapacity + m_uGrowBy) * sizeof(SeParticleStyleChange), 0x10));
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
	const int layer = static_cast<SeInstanceParticleReferenceNode*>(m_pNode.Get())->GetSystemLayer();
	const float key = reverse == 0 ? (depth + 1000000.0f) : (1000000.0f - depth);
	entry->m_depthKey = key;
	entry->m_key[1] = layer - 0x15;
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
	const unsigned long long key = SlSceneSortEntry::MakeKey(opaque, node->GetLayer() - 0x95, -position.Z());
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
	Se_TPointerArray<SeInstanceParticleSystemNode >& active = m_activeSystems;
	if (active.GetSize() == 0 || active.m_ppItems != 0)
	{
		for (unsigned int i = 0; i < active.GetSize(); ++i)
		{
			if (active[i] == system)
			{
				active.RemoveAtSwap(i);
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
	Se_TPointerArray<SeInstanceParticleSystemNode >& active = m_activeSystems;
	if (active.Find(system) != 0)
	{
		SlDebugPrintf(SlDebugLevel_Error, "Particle System Added Twice - ActivatedTwice ?");
		m_activeLock.Unlock();
		return;
	}
	active.Add(system);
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
		SeParticleStyleChange* const data = static_cast<SeParticleStyleChange*>(g_SlParticleAllocator.m_pAllocLow(capacity * sizeof(SeParticleStyleChange), 0x10));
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
	SeParticleStyleChangeList& changes = m_styleChanges;
	for (unsigned int i = 0; i < changes.m_uCount; ++i)
	{
		if (changes.m_pData[i].m_pEmitter == emitter)
		{
			lock.Unlock();
			return;
		}
	}
	if (changes.m_uCapacity <= changes.m_uCount)
	{
		changes.Grow();
	}
	if (changes.m_uCount < changes.m_uCapacity)
	{
		SeParticleStyleChange& change = changes.m_pData[changes.m_uCount];
		change.m_pSystemNode = systemNode;
		change.m_pEmitter = emitter;
		change.m_pStyle = style;
		++changes.m_uCount;
	}
	lock.Unlock();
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
	SlRenderer::AddRenderTask(this, &SeParticleManager::RenderTaskOnRender, 0, 0);
	SlParticle_Platform::StartRender();
}

void SeParticleManager::OnPostRenderDisplayLists()
{
	SlRenderer::AddRenderTask(this, &SeParticleManager::OnRenderingComplete, 0, 0);
}

void SeParticleManager::OnEmitterSystemFound(SeGraphNode*)
{
}

void SeParticleManager::DoFrameEndThreadSafeJobs()
{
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
	SeNodeRefArray& nodes = m_deletingNodes;
	if (InterlockedExchangeAdd(&nodes.m_count, 0) != 0)
	{
		m_locks[kDeletingLock].Lock();
		for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&nodes.m_count, 0)); ++i)
		{
			static_cast<SeGraphNode*>(nodes.m_ppItems[i])->RemoveFromGraph(1);
			SeNodeRelease::Release(nodes.m_ppItems[i]);
		}
		nodes.Destroy();
		m_locks[kDeletingLock].Unlock();
	}
}

void SeParticleManager::OnSynchronisedUpdate()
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
				// The empty function called here is left out; its name is unknown.
			}
			system->TickContainers();
		}
	}
	m_activeLock.Unlock();
	SlParticle::EndFrame();
	DoFrameEndThreadSafeJobs();
	// (on m_tPlatform) The empty function called here is left out; its name is unknown.
	g_SeParticleManager_UpdateDone.Signal();
}

SeParticleManager::SeParticleManager()
	: m_tPlatform(this)
{
	m_vertexDecl.Reset();
	SetUidName("SeParticleManager", 1);
	m_paramsScale = 1.0f;
	m_paramsFlag = 0;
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
	elements[1].Set(0, 0xC, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 0x10, SlVertexElementType_Half, 4, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 0x18, SlVertexElementType_Half, 4, SlVertexElementUsage_TexCoord, 1);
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
	void* const memory = SeSceneGraphCache_v2::AllocHigh(heapSize, 0x10);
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
	params.m_taskCapacity = 0x800;
	int memorySize;
	SeRender_GetDefaultFlags(&memorySize);
	params.m_memorySize = memorySize;
	SlParticle::Init(params);
	m_flushSystems.Reserve(0x80);
	m_flushSystems.m_uGrowBy = 0x80;
	m_resetSystems.Reserve(0x200);
	m_resetSystems.m_uGrowBy = 0x80;
	m_styleChanges.Reserve(0x100);
	m_styleChanges.m_uGrowBy = 0x80;
	m_vertexDecl = SlResPtr<SlVertexDeclaration>();
	m_material = SlResPtr<SlMaterial2>();
	SlRenderer::AddRenderTask(this, &SeParticleManager::RegisterMaterial_Task, 0, 0);
	SlRenderer::AddRenderTask(this, &SeParticleManager::CreateResources_Task, 0, 0);
	return SeManagerBase::OnCreateObjects();
}

void __stdcall SeRender_GetDefaultFlags(int* flags)
{
	*flags = 0x2000;
}
