// The physics manager owns the physics world (an SlPhysicsManager from the global allocator) and a collision
// ray of its own ("SePhysicsRay") that it adds to the world's collision world. Opening it routes the physics
// library's memory through the scene graph cache's high allocator, steps the world each frame before the
// update (by the clock's frame time and step count) and closing it destroys the world. ResetWorld (the game
// manager's, when a game starts outside the tools) makes a new world in place of the old one.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlPhysics/Common/SlCollisionWorld.h"
#include "SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlCore/Common/SlSceneLock.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeRttiTemplates.h"
#include <new>
#include <string.h>

SePhysicsManager* SePhysicsManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3CC

namespace SeSceneGraphCache_v2 { void* AllocHigh(unsigned int size, unsigned int alignment); }  // 0x0050C7B0
namespace SeSceneGraphCache_v2 { void Free(void* memory); }  // 0x0050C7D0

int SePhysicsManager::OnCreateObjects()
{
	SlCollisionRegistration::Init();
	return 1;
}

void SePhysicsManager::OnDeleteObjects()
{
}

SE_RTTI* SePhysicsManager::GetSE_RTTI() const  // 0x0052AA60
{
	return &SePhysicsManager::m_SE_RTTI;
}

SE_RTTI* SePhysicsManager::GetSE_RTTIPtr() const
{
	return &SePhysicsManager::m_SE_RTTI;
}

SeManagerBase* SePhysicsManager::GetManager() const  // 0x0052AA70
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SePhysicsManager::GetManagerListVisible()  // 0x0052AA90
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SePhysicsManager::GetMetaFileSerialise() const  // 0x0052AAA0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SePhysicsManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0052AAB0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SePhysicsManager::SePhysicsManager()
{
	m_pPhysicsManager = 0;
	m_iPriority = 0x1000000;
}

void SePhysicsManager::OnClose()
{
	SlPhysicsManager::DestroyConnection();
	delete m_pPhysicsManager;
}

void SePhysicsManager::OnPreUpdate()
{
	// not the original's OnUpdate(frameTime, frameSteps) and UpdateConnection: the tick loop runs the steps, one a tick
	// (SePhysicsManager_Tick), and the rest at the 60 Hz tick's end (SePhysicsManager_EndTicks). This needs a slower tick
	// (60 Hz, at its first tick, with its clock): what follows begins the steps of the whole 60 Hz tick
	SeTickRate::TickPart held(SeTickRate::kPart_Held, 0.0f, true);
	if (held.m_runs == 0)
	{
		return;
	}
	const SlMutexLock scene(SlSceneLock_Get());  // before the physics manager's (SlSceneLock.h)
	m_pPhysicsManager->m_stepLength = SeTickRate::Dt();
	m_pPhysicsManager->BeginTicks(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
}

// Not in the original: one tick's physics step (SeApp::RunTickGroupFrame). The step's callbacks use the scene, whose
// lock comes before the physics manager's (SlSceneLock.h).
void SePhysicsManager_Tick()
{
	SePhysicsManager* const manager = SePhysicsManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0 && manager->m_pPhysicsManager != 0)
	{
		const SlMutexLock scene(SlSceneLock_Get());
		manager->m_pPhysicsManager->Tick();
	}
}

// the end of OnPreUpdate, after the 60 Hz tick's steps
void SePhysicsManager_EndTicks()
{
	SePhysicsManager* const manager = SePhysicsManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0 && manager->m_pPhysicsManager != 0)
	{
		const SlMutexLock scene(SlSceneLock_Get());
		manager->m_pPhysicsManager->EndTicks();
	}
	SlPhysicsManager::UpdateConnection();
}

unsigned int SePhysicsManager_HashBodies()
{
	SePhysicsManager* const manager = SePhysicsManager::ms_pSE_RTTI_SINGLETON;
	return manager != 0 && manager->m_pPhysicsManager != 0 ? manager->m_pPhysicsManager->HashBodies() : 0;
}

// a new physics world in place of the old one (none while the tools run)
int SePhysicsManager::ResetWorld()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return 0;
	}
	if (m_pPhysicsManager != 0)
	{
		m_pPhysicsManager->UnExposeVariables();
		delete m_pPhysicsManager;
		m_pPhysicsManager = 0;
	}
	m_pPhysicsManager = new SlPhysicsManager();
	m_pPhysicsManager->m_running = 1;
	m_pPhysicsManager->m_world.Add(&m_ray);
	m_pPhysicsManager->ExposeVariables();
	return 1;
}

// the app's callbacks 0 and 3, the render debug node flag, the physics library's memory through the engine's,
// then the world and the ray in it
int SePhysicsManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 0);
	SeApp::ms_pSingleton->AddCallback(this, 3);
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	SlPhysicsAllocator::ms_pAllocateFunc = &SeSceneGraphCache_v2::AllocHigh;
	SlPhysicsAllocator::ms_pFreeFunc = &SeSceneGraphCache_v2::Free;
	SlPhysicsManager* const physics = new SlPhysicsManager();
	m_pPhysicsManager = physics;
	physics->m_running = 1;
	SlCollisionRay* const ray = &m_ray;
	ray->SetName("SePhysicsRay");
	m_pPhysicsManager->m_world.Add(ray);
	SlPhysicsManager::CreateConnection(50123);
	m_pPhysicsManager->ExposeVariables();
	return 1;
}
