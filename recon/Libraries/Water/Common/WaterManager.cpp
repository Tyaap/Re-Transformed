#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Water13Node.h"
#include "WaterManager.h"
#include "WaterRegistration.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "WaterFloaterData.h"
#include "AfterburnerWaterShaderDefinition.h"
#include "LavaShader1Definition.h"
#include "Water13Renderable.h"
#include "Water13Simulation.h"
#include "WaterShader2Definition.h"
#include "WaterShader3Definition.h"
#include "WaterShader4Definition.h"
#include "WaterTrailTypes.h"
#include "WaterTrailDefinition.h"
#include "SlMaths/Common/SlVector4.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlMemory/Common/SlMemory.h"
#include "SimulationVisitor.h"
#include "WaterPropertiesQuadVisitor.h"
#include "SimulationCoordinateQuadVisitor.h"
#include "Water13SplashDefinition.h"
#include "IWaterCallback.h"
#include "ClassWaterCallback.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBase.h"
#include "WaterSceneThread.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SimulationGroupVisitor.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "WaterSceneTaskHD.h"
#include "WaterTrail.h"
#include <stddef.h>
#include <string.h>
#include <vector>
#include <new>
#include <windows.h>

class SeMenu;
struct WaterSurfacePropertiesBase;
namespace Water13CircularSplash { class Splash; }
namespace Water13TidalWave { class Splash; }

namespace
{
	typedef std::vector< Water13Simulation*> SimulationVector;
}

bool bAddDefaultWindow = true;  // 0x00BC22BD  bAddDefaultWindow, a static of OnUpdate
WaterManager* WaterManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F8

void WaterManager::FillAllWater(bool immediately)
{
	if (m_filled != 0)
	{
		return;
	}
	m_filled = 1;
	m_instanceLock.Lock();
	++m_instanceWalks;
	const SeManagedNodeMap::const_iterator end = m_pInstances->end();
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != end; ++node)
	{
		if (node->second->DerivesFrom(Water13InstanceNode::m_SE_RTTI) != 0)
		{
			static_cast<Water13InstanceNode*>(node->second)->Fill(immediately);
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void WaterManager::ToggleAllWater()
{
	if (m_filled != 0)
	{
		FillAllWater(false);
	}
	else
	{
		EmptyAllWater(false);
	}
}

void WaterManager::OnCreateStaticData(SlRenderContext& context, void* data)
{
	Water13Renderable::OnCreateStaticData(context, data);
	WaterTrail::OnCreateStaticData(context, data);
	WaterShader2DefinitionNode::OnCreateStaticData(context, data);
	WaterShader3DefinitionNode::OnCreateStaticData(context, data);
	WaterShader4DefinitionNode::OnCreateStaticData(context, data);
	LavaShader1DefinitionNode::OnCreateStaticData(context, data);
	WaterTrailDefinitionNode::OnCreateStaticData(context, data);
	AfterburnerWaterShaderDefinitionNode::OnCreateStaticData(context, data);
}

void WaterManager::OnPreIntergrate(float dt)
{
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	const bool running = physics->m_running != 0 || physics->m_singleStepDone != 0;
	if (dt > 0.0f && running)
	{
		SlSimdMath::SlVector4 step;
		const SlSimdMath::SlVec splat = SlSimdMath::SlVec::Splat(dt);
		splat.Store(step);
		(splat + SlSimdMath::SlVec(m_time)).Store(m_time);
		m_simulationLock.Lock();
		for (std::vector< Water13Simulation*>::const_iterator it = m_simulations.begin(); it != m_simulations.end(); ++it)
		{
			(*it)->PreIntergrate(step, dt);
		}
		m_simulationLock.Unlock();
	}
}

// Floaters are a doubly linked list from m_pFloaters; a new one goes to the front. The global allocator (found on first use)
// makes and frees them.
WaterFloaterData* WaterManager::AllocFloater()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	WaterFloaterData* const floater = static_cast<WaterFloaterData*>(g_pGlobalAllocator->Alloc(sizeof(WaterFloaterData), 16, 0, 1));
	if (floater != 0)
	{
		if (m_pFloaters != 0)
		{
			m_pFloaters->m_pPrev = floater;
		}
		floater->m_pSimulation = 0;
		floater->m_pNext = m_pFloaters;
		floater->m_pPrev = 0;
		m_pFloaters = floater;
	}
	return floater;
}

void WaterManager::FreeFloater(WaterFloaterData* floater)
{
	if (floater->m_pPrev != 0 && floater->m_pNext != 0)
	{
		floater->m_pPrev->m_pNext = floater->m_pNext;
		floater->m_pNext->m_pPrev = floater->m_pPrev;
	}
	else if (floater->m_pPrev != 0)
	{
		floater->m_pPrev->m_pNext = 0;
	}
	else
	{
		m_pFloaters = floater->m_pNext;
		if (floater->m_pNext != 0)
		{
			floater->m_pNext->m_pPrev = 0;
		}
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(floater, 0);
}

void WaterManager::EmptyAllWater(bool immediately)
{
	if (m_filled == 0)
	{
		return;
	}
	m_filled = 0;
	m_instanceLock.Lock();
	++m_instanceWalks;
	const SeManagedNodeMap::const_iterator end = m_pInstances->end();
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != end; ++node)
	{
		if (node->second->DerivesFrom(Water13InstanceNode::m_SE_RTTI) != 0)
		{
			static_cast<Water13InstanceNode*>(node->second)->Empty(immediately);
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void WaterManager::ResetNodeBaseFlagOnAllWater(unsigned int flags)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	const SeManagedNodeMap::const_iterator end = m_pInstances->end();
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != end; ++node)
	{
		SeNodeBase* const instance = node->second;
		instance->ModifyNodeBaseFlags(0, flags);
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void WaterManager::SetNodeBaseFlagOnAllWater(unsigned int flags)
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	const SeManagedNodeMap::const_iterator end = m_pInstances->end();
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != end; ++node)
	{
		SeNodeBase* const instance = node->second;
		instance->ModifyNodeBaseFlags(flags, 0);
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

// The water properties at a point: a simulation visitor (with a water properties quad visitor)
// visits the simulations under their lock until one has water there.
bool WaterManager::GetWaterProperties(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& range, WaterSurfacePropertiesBase* properties, unsigned int mask) const
{
	Water13Visitors::WaterPropertiesQuadVisitor quad;
	Water13Visitors::SimulationVisitor visitor(point, range, properties, &quad, mask);
	m_simulationLock.Lock();
	for (std::vector< Water13Simulation*>::const_iterator simulation = m_simulations.begin(); simulation != m_simulations.end(); ++simulation)
	{
		if (visitor.VisitSimulation(*simulation) != 0)
		{
			m_simulationLock.Unlock();
			return true;
		}
	}
	m_simulationLock.Unlock();
	return false;
}

void WaterManager::Splash(const SlSimdMath::SlVector4& point, const Water13CircularSplash::Definition& splash, unsigned int mask)
{
	if (splash.m_range <= 0.0f)
	{
		return;
	}
	const SlSimdMath::SlVector4 range = SlSimdMath::SimdFloat(10.0f);
	Water13Visitors::SimulationCoordinateQuadVisitor quad;
	Water13Visitors::SimulationVisitor visitor(point, SlSimdMath::SimdFloatArg(range), 0, &quad, mask);
	m_simulationLock.Lock();
	for (std::vector< Water13Simulation*>::const_iterator simulation = m_simulations.begin(); simulation != m_simulations.end(); ++simulation)
	{
		if (visitor.VisitSimulation(*simulation) != 0)
		{
			(*simulation)->Splash(point, quad, splash);
		}
	}
	m_simulationLock.Unlock();
}

void WaterManager::Splash(const SlSimdMath::SlVector4& point, const Water13TidalWave::Definition& wave, unsigned int mask)
{
	const SlSimdMath::SlVector4 range = SlSimdMath::SimdFloat(10.0f);
	Water13Visitors::SimulationCoordinateQuadVisitor quad;
	Water13Visitors::SimulationVisitor visitor(point, SlSimdMath::SimdFloatArg(range), 0, &quad, mask);
	m_simulationLock.Lock();
	for (std::vector< Water13Simulation*>::const_iterator simulation = m_simulations.begin(); simulation != m_simulations.end(); ++simulation)
	{
		if (visitor.VisitSimulation(*simulation) != 0)
		{
			(*simulation)->Splash(quad, wave);
		}
	}
	m_simulationLock.Unlock();
}

template class ClassWaterCallback< WaterTrail>;

static SlMutex g_WaterManager_taskLock;

WaterTaskLock::WaterTaskLock()
{
	g_WaterManager_taskLock.Lock();
}

WaterTaskLock::~WaterTaskLock()
{
	g_WaterManager_taskLock.Unlock();
}

void WaterManager::AddTrail(WaterTrail* trail)
{
	trail->m_pNext = m_pTrails;
	m_pTrails = trail;
}

void WaterManager::RemoveTrail(WaterTrail* trail)
{
	WaterTrail* previous = 0;
	for (WaterTrail* current = m_pTrails; current != 0; current = current->m_pNext)
	{
		if (current == trail)
		{
			if (previous != 0)
			{
				previous->m_pNext = current->m_pNext;
			}
			else
			{
				m_pTrails = current->m_pNext;
			}
			return;
		}
		previous = current;
	}
}

// Opened: the app calls the manager back (kinds 1-3); the task semaphores start with no buffer
// written and one free (each up to 2).
int WaterManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	SeApp::ms_pSingleton->AddCallback(this, 3);
	m_tasksQueued.Create(2, 0);
	m_tasksFree.Create(2, 1);
	// not in the original: the water's time and its trails go to the render thread at every tick, the time the
	// physics steps moved it on (OnPreIntergrate) handed on at the tick it was stepped (SeTickRate.h: the whole update
	// at the tick rate); the trails are drawn from the newest tick (WaterTrail_FrameOffset)
	return SeManagerBase::OnOpen();
}

// The objects go: the static render data is destroyed on the render thread and the water
// resources' handlers come out.
void WaterManager::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &WaterManager::OnDestroyStaticData, 0, 0);
	WaterRegistration::Destroy();
}

void WaterManager::OnDelete()
{
	SeManagerBase::OnDelete();
}

// Once every manager exists: the water resources' handlers go in, the static render data is made
// on the render thread, and the water scene task gets its default settings.
void WaterManager::OnPostManagersInitialised()
{
	WaterRegistration::Create();
	SlRenderer::AddRenderTask(this, &WaterManager::OnCreateStaticData, 0, 0);
	const WaterSceneTaskCreationParams params;
	WaterSceneTask_InitialiseStatic(&params);
}

// a water task that calls a function with its data
class StaticWaterCallback : public IWaterCallback
{
public:
	typedef void (*Function)(void* task);

	explicit StaticWaterCallback(Function function) : m_function(function)
	{
	}

	virtual void ExecuteTask(void* task)
	{
		m_function(task);
	}

	Function m_function;
};

namespace
{
	const unsigned int kTaskSize_External = 0x80000000;

	struct TaskHeader
	{
		union
		{
			unsigned int m_dataOffset;  // from the task
			void* m_pData;              // the data's address (kTaskSize_External)
		};
		unsigned int m_size;
		unsigned int m_reserved[sizeof(void*) == 8 ? 1 : 2];
	};

	// a static task after its header: the callback in its slot (ClassWaterCallbackSlot), then the task's data
	struct StaticTaskSlot
	{
		explicit StaticTaskSlot(StaticWaterCallback::Function function) : m_callback(function)
		{
		}

		StaticWaterCallback m_callback;
		void* m_spare[2];
		char m_data[1];
	};
	static_assert(offsetof(StaticTaskSlot, m_data) == sizeof(ClassWaterCallbackSlot), "a static task's data follows the slot");

	// the render thread's water time moved on by the task's time vector
	void WaterTrail_OnUpdateTime(void* task)
	{
		WaterTrail::sm_vTime = SlSimdMath::SlVec(*static_cast<const SlSimdMath::SlVector4*>(task)) + WaterTrail::sm_vTime;
	}

	// the render thread's water time back to zero (its address queued)
	void WaterTrail_OnReset(void*)
	{
		WaterTrail::sm_vTime = SlSimdMath::SlVec::Zero();
	}
}

namespace
{
	// the water tasks from begin to end run, in order
	void WaterManager_RunTasks(char* begin, char* end)
	{
		for (char* task = begin; task != end; task += reinterpret_cast<const TaskHeader*>(task)->m_size & ~kTaskSize_External)
		{
			const TaskHeader* const header = reinterpret_cast<const TaskHeader*>(task);
			void* const data = (header->m_size & kTaskSize_External) != 0 ? header->m_pData
				: task + header->m_dataOffset + 16;
			reinterpret_cast<IWaterCallback*>(const_cast<TaskHeader*>(header + 1))->ExecuteTask(data);
		}
	}

	// Not in the original: on the render thread, a block of an update's water tasks (WaterManager_HandOverBlock): the
	// tasks after a 32-byte head holding their size, then the block freed; then the rest of the original's flush (the
	// pass and the windows' tasks), also when no tasks were written
	void WaterManager_RunBlock(SlRenderContext&, void* data)
	{
		char* const block = static_cast<char*>(data);
		if (block != 0)
		{
			WaterManager_RunTasks(block + 32, block + 32 + *reinterpret_cast<const unsigned int*>(block));
			_aligned_free(block);
		}
		WaterManager_FlushScene();
	}

	// Not in the original: the loop's hand-over at the end of an update (SeTickRate::g_tickLoop). The render thread may
	// be parked until the next frame with the other buffer not yet run, so instead of waiting for it the written tasks
	// go to it in a block of their own, queued where the original queued its flush: they run before anything the
	// next updates queue (a trail's or splash's destruction among them), as they did in the original.
	void WaterManager_HandOverBlock(WaterManager* manager)
	{
		manager->m_instanceLock.Lock();
		manager->m_instanceLock.Unlock();
		char* block = 0;
		{
			// (let go before the block is queued: a full ring waits for the render thread, which may want the lock)
			const WaterTaskLock lock;
			WaterTaskBuffer& buffer = manager->m_taskBuffers[manager->m_taskWrite];
			if (buffer.m_size != 0)
			{
				block = static_cast<char*>(_aligned_malloc(buffer.m_size + 32, 32));
				*reinterpret_cast<unsigned int*>(block) = buffer.m_size;
				memcpy(block + 32, buffer.m_data, buffer.m_size);
				buffer.m_size = 0;
			}
		}
		SlRenderer::QueueFunctionTask(&WaterManager_RunBlock, block, 0);
	}
}

// the simulations' vector members, reserve and push_back among them
template class std::vector< Water13Simulation*>;

// End of the update: the render thread may run what was written. Taking the instance lock once waits out a walk of
// the instances; the writer then moves to the other buffer, once it is free. A buffer that had to grow is replaced
// here at its new capacity. (Not in the original: the loop hands over without waiting, WaterManager_HandOverBlock.)
void WaterManager::OnPostUpdate()
{
	if (SeTickRate::g_tickLoop != 0)
	{
		WaterManager_HandOverBlock(this);
		return;
	}
	m_tasksQueued.Signal();
	m_instanceLock.Lock();
	m_instanceLock.Unlock();
	WaterSceneTask_PostUpdate();
	{
		const WaterTaskLock lock;
		m_taskWrite ^= 1;
	}
	m_tasksFree.Wait();
	if (m_bufferFreeDelay != 0)
	{
		--m_bufferFreeDelay;
		WaterTaskBuffer& buffer = m_taskBuffers[m_taskWrite];
		SlGlobalFree(buffer.m_data, 0);
		buffer.m_data = static_cast<char*>(SlGlobalMalloc(buffer.m_capacity, 32, 0, 1));
	}
}

// Water tasks: the main thread writes tasks into one of two byte buffers (0xC bytes each: data, size, capacity; the one
// written is named by a byte) and the render thread runs the other. A task is a 0x10-byte header (the offset of its data
// from the callback, or the data's address when bit 31 of the size word is set, and the task's size), the callback (an
// IWaterCallback) and its data after it. The buffers change hands through two counting semaphores (with their wait
// handles). The manager also keeps a time vector that a task adds to the render thread's copy, the trails (linked through
// a word of each) and the simulations (a vector under the lock).
WaterTaskBuffer::WaterTaskBuffer()
{
	m_size = 0;
	m_capacity = 8192;
	m_data = static_cast<char*>(SlGlobalMalloc(8192, 32, 0, 1));
}

// Room for eight simulations; the two task semaphores wait for OnOpen.
WaterManager::WaterManager()
	: m_filled(0),
	m_taskWrite(0),
	m_taskRead(0),
	m_bufferFreeDelay(0),
	m_pTrails(0),
	m_pFloaters(0)
{
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_time);
	m_simulations.reserve(8);
}

WaterManager::~WaterManager()
{
}

// room for a task of `size` bytes at the end of the buffer being written (grown in 0x400 byte
// steps, 32 byte aligned)
void* WaterManager::AllocTask(unsigned int size)
{
	WaterTaskBuffer& buffer = m_taskBuffers[m_taskWrite];
	if (buffer.m_size + size > buffer.m_capacity)
	{
		buffer.m_capacity = (buffer.m_size + size + 0x41F) & ~0x1Fu;
		char* const grown = static_cast<char*>(SlGlobalMalloc(buffer.m_capacity, 32, 0, 1));
		memcpy(grown, buffer.m_data, buffer.m_size);
		SlGlobalFree(buffer.m_data, 0);
		buffer.m_data = grown;
	}
	const unsigned int at = buffer.m_size;
	buffer.m_size = at + size;
	return buffer.m_data + at;
}

// the static render data of every water class destroyed
void WaterManager::OnDestroyStaticData(SlRenderContext& context, void* data)
{
	AfterburnerWaterShaderDefinitionNode::OnDestroyStaticData(context, data);
	WaterTrailDefinitionNode::OnDestroyStaticData(context, data);
	LavaShader1DefinitionNode::OnDestroyStaticData(context, data);
	WaterShader4DefinitionNode::OnDestroyStaticData(context, data);
	WaterShader3DefinitionNode::OnDestroyStaticData(context, data);
	WaterShader2DefinitionNode::OnDestroyStaticData(context, data);
	WaterTrail::OnDestroyStaticData(context, data);
	Water13Renderable::OnDestroyStaticData(context, data);
}

// the manager reset, the render thread's time cleared and the time vector zeroed
int WaterManager::OnReset()
{
	const int result = SeManagerBase::OnReset();
	const WaterTaskLock lock;
	TaskHeader* const header = static_cast<TaskHeader*>(AllocTask(sizeof(TaskHeader) + offsetof(StaticTaskSlot, m_data)));
	new (header + 1) StaticTaskSlot(WaterTrail_OnReset);
	header->m_dataOffset = offsetof(StaticTaskSlot, m_data);
	header->m_size = sizeof(TaskHeader) + offsetof(StaticTaskSlot, m_data);
	for (int i = 0; i < 4; ++i)
	{
		m_time[i] = 0.0f;
	}
	return result;
}

// The first update puts the main window in the water scene task. When time has passed, the
// render thread's time moves on by it and every trail updates there; the time vector is then
// zeroed.
void WaterManager::OnUpdate()
{
	if (bAddDefaultWindow && SeWindowManager::GetDefaultWindow().Get() != 0)
	{
		WaterSceneTask::AddWindow(SeWindowManager::GetDefaultWindow());
		bAddDefaultWindow = false;
	}
	// no lane of the time above zero: nothing to move on
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec::Zero();
	if (SlSimdMath::MoveMask(SlSimdMath::CmpLt(zero, SlSimdMath::SlVec(m_time))) == 0)
	{
		return;
	}
	const WaterTaskLock lock;
	TaskHeader* const stepHeader = static_cast<TaskHeader*>(AllocTask(sizeof(TaskHeader) + offsetof(StaticTaskSlot, m_data) + sizeof(m_time)));
	StaticTaskSlot* const slot = new (stepHeader + 1) StaticTaskSlot(WaterTrail_OnUpdateTime);
	stepHeader->m_dataOffset = offsetof(StaticTaskSlot, m_data);
	stepHeader->m_size = sizeof(TaskHeader) + offsetof(StaticTaskSlot, m_data) + sizeof(m_time);
	SlSimdMath::SlVec(m_time).Store(reinterpret_cast<float*>(slot->m_data));
	for (WaterTrail* trail = m_pTrails; trail != 0; trail = trail->m_pNext)
	{
		TaskHeader* const header = static_cast<TaskHeader*>(AllocTask(kClassWaterTask_Size));
		new (header + 1) ClassWaterCallback< WaterTrail>(trail, &WaterTrail::OnUpdate);
		header->m_dataOffset = sizeof(ClassWaterCallbackSlot);
		header->m_size = kClassWaterTask_Size;
	}
	zero.Store(m_time);
}

// a simulation added once, under the simulation lock
void WaterManager::AddSimulation(Water13Simulation* simulation)
{
	m_simulationLock.Lock();
	SimulationVector::iterator it = m_simulations.begin();
	while (it != m_simulations.end() && *it != simulation)
	{
		++it;
	}
	if (it == m_simulations.end())
	{
		m_simulations.push_back(simulation);
	}
	SeTickRate::g_statWaterBodies = static_cast<unsigned int>(m_simulations.size());  // not in the original: self test
	m_simulationLock.Unlock();
}

// a simulation taken out: the floaters on it forget it, and it leaves the vector
void WaterManager::RemoveSimulation(Water13Simulation* simulation)
{
	m_simulationLock.Lock();
	for (WaterFloaterData* floater = m_pFloaters; floater != 0; floater = floater->m_pNext)
	{
		if (floater->m_pSimulation == simulation)
		{
			floater->m_pSimulation = 0;
		}
	}
	SimulationVector::iterator it = m_simulations.begin();
	while (it != m_simulations.end() && *it != simulation)
	{
		++it;
	}
	if (it != m_simulations.end())
	{
		m_simulations.erase(it);
	}
	SeTickRate::g_statWaterBodies = static_cast<unsigned int>(m_simulations.size());  // not in the original: self test
	m_simulationLock.Unlock();
}

// The render thread's turn: wait for a written buffer, run its tasks, empty it and take the other,
// then let the main thread have one more (unless it has them all).
void WaterManager::ExecuteWaterTasks()
{
	m_tasksQueued.Wait();
	const unsigned int read = m_taskRead;
	WaterTaskBuffer& buffer = m_taskBuffers[read];
	WaterManager_RunTasks(buffer.m_data, buffer.m_data + buffer.m_size);
	buffer.m_size = 0;
	m_taskRead ^= 1;
	m_tasksFree.Signal();
}

// The water properties at several points (`count` of them): a simulation group visitor (with a
// water properties quad visitor) visits the simulations under their lock until one is done.
void WaterManager::GetWaterProperties(const SlSimdMath::SlVector4* points, const SlSimdMath::SlSimdFloat* ranges, WaterSurfacePropertiesBase** properties,
	unsigned int count, unsigned int mask) const
{
	Water13Visitors::WaterPropertiesQuadVisitor quad;
	Water13Visitors::SimulationGroupVisitor visitor(points, ranges, properties, count, quad, mask);
	m_simulationLock.Lock();
	for (std::vector< Water13Simulation*>::const_iterator simulation = m_simulations.begin(); simulation != m_simulations.end(); ++simulation)
	{
		if (visitor.VisitSimulation(*simulation) != 0)
		{
			break;
		}
	}
	m_simulationLock.Unlock();
}

void WaterManager::InitialiseFloater(const SlSimdMath::SlVector4& point, WaterFloaterData& floater, SlSimdMath::SlVector4& normal, unsigned int mask)
{
	SlSimdMath::SlSimdFloat range(10.0f);
	Water13Visitors::SimulationCoordinateQuadVisitor quad;
	Water13Visitors::SimulationVisitor visitor(point, range, 0, &quad, mask);
	m_simulationLock.Lock();
	for (std::vector< Water13Simulation*>::const_iterator simulation = m_simulations.begin(); simulation != m_simulations.end(); ++simulation)
	{
		if (visitor.VisitSimulation(*simulation) == 0)
		{
			continue;
		}
		using namespace SlSimdMath;
		floater.m_origin = quad.m_cell.m_centre;
		ClearW(SlVec(quad.m_cell.m_normal)).Store(floater.m_direction);
		floater.m_coordinate = quad.m_cell.m_position;
		floater.m_pSimulation = *simulation;
		const SlVec coordinate(floater.m_direction);
		TransformNormal(coordinate, (*simulation)->m_matrix).Store(normal);
		break;
	}
	m_simulationLock.Unlock();
}

SE_RTTI* WaterManager::GetSE_RTTI() const  // 0x004548E0
{
	return &WaterManager::m_SE_RTTI;
}

SE_RTTI* WaterManager::GetSE_RTTIPtr() const
{
	return &WaterManager::m_SE_RTTI;
}

SeManagerBase* WaterManager::GetManager() const  // 0x004548F0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int WaterManager::GetManagerListVisible()  // 0x00454910
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaterManager::GetMetaFileSerialise() const  // 0x00454920
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaterManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00454930
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void WaterManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00454A80
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszCategory = "Water";
}

// a pointer vector's new element made from a value
void PointerVector_ConstructElement(void** slot, void* const* value)
{
	if (slot != 0)
	{
		*slot = *value;
	}
}
