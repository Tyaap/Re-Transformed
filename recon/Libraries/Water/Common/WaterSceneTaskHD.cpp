// A helper of the HD water scene task: adds a value to a singly linked list (8-byte nodes: next,
// value; new nodes go at the head) unless the list already holds it.
#include "WaterSceneTaskHD.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlRender/Common/SlRenderer.h"
#include "Water13Renderable.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlSceneManager.inl"
#include "WaterNodes.h"
#include "WaterSceneTaskGuard.h"
#include "WaterSceneThread.h"
#include "SlSceneManager/Common/SlSceneTask.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlLight.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneCamera.h"
#include "SlSceneManager/Common/SlSceneForwardRenderTask.h"
#include "SlSceneManager/Common/SlSceneForwardRenderAllTask.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlMutex.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlDisplay.h"
#include "WaterManager.h"
#include "SlSceneManager/Common/SlSceneTaskList.h"
#include <new>
#include <windows.h>

void WaterSceneTask_AddWater(SlRenderContext&, void* data);
void WaterSceneTask_UpdateWaterMatrix(SlRenderContext&, void* data);
void WaterSceneTask_RemoveWater(SlRenderContext&, void* data);

SceneEntityListNode* WaterSceneTask::sm_pSceneTrailList;  // 0x00E9A920
SceneEntityListNode* WaterSceneTask::sm_pSceneWaterList;  // 0x00E9A91C
unsigned int WaterSceneTask::sm_uiBuildTrailsFrameId;  // 0x00E9A930
unsigned int WaterSceneTask::sm_uiTrailsBuiltFrameId;  // 0x00E9A934

// the water's cached light vector (copied from the first scene light the water's light mask
// matches), zero until then
__m128 WaterSceneTask::sm_vShadowLightColour = SlSimdMath::SlVec::Splat(0.0f).m;  // 0x00EC0070

// the settings of the running thread (WaterSceneTask_InitialiseStatic)
WaterSceneTaskCreationParams WaterSceneTask::sm_tParams;  // 0x00EC0044 (initializer 0x0095B990)
SlSceneRef<WaterSceneTask::GuardSceneObject> WaterSceneTask::sm_pGuardSceneObject;  // 0x00EC006C
SlMutex WaterSceneTask::sm_tWindowAndTaskListMutex;  // 0x00EC0080
bool WaterSceneTask::sm_bWaterIsTranslucent = true;  // 0x00BC0984
WaterSceneTaskWindow* WaterSceneTask::sm_pInactiveWindowAndTaskList;  // 0x00E9A924
WaterSceneTaskWindow* WaterSceneTask::sm_pActiveWindowAndTaskList;  // 0x00E9A928
unsigned int WaterSceneTask::sm_uiActiveWindowCount;  // 0x00E9A92C

void WaterSceneTask_AddEntity(SceneEntityListNode** list, void* value)
{
	for (SceneEntityListNode* node = *list; node != 0; node = node->m_pNext)
	{
		if (node->m_pEntity == value)
		{
			return;
		}
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	SceneEntityListNode* const node = static_cast<SceneEntityListNode*>(g_pGlobalAllocator->Alloc(sizeof(SceneEntityListNode), 4, 0, 0));
	node->m_pNext = *list;
	node->m_pEntity = static_cast<SlSceneEntity*>(value);
	*list = node;
}

// The render tasks QueueBegin / QueueEnd hand a counted entity to (its count raised when queued):
// beginning makes its wanted layers the current ones, ending clears them; then the reference is
// let go.
void WaterSceneTask_ActivateRenderWater(SlRenderContext&, void* data)
{
	SlSceneEntity* const entity = static_cast<SlSceneEntity*>(data);
	entity->SetLayerMask(entity->m_drawFlags);
	SlSceneRef<SlSceneEntity>::Release(entity);
}

void WaterSceneTask_DeactivateRenderWater(SlRenderContext&, void* data)
{
	SlSceneEntity* const entity = static_cast<SlSceneEntity*>(data);
	entity->SetLayerMask(0);
	SlSceneRef<SlSceneEntity>::Release(entity);
}

int WaterSceneTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(WaterSceneTask::ClassId()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

WaterSceneTask::WaterSceneTask()
{
	m_name = "WaterSceneTask";
}

WaterSceneTask::~WaterSceneTask()
{
}

// The guard entity
int WaterSceneTask::GuardSceneObject::Id() const
{
	return WaterSceneTask::GuardSceneObject::ClassId();
}

int WaterSceneTask::GuardSceneObject::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(WaterSceneTask::GuardSceneObject::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneEntity::ClassId()) || SlSceneObject::Is(id) != 0;
}

// the frame queued since the last flush waits for the render thread, then the trail work does
void WaterSceneTask_WaterRenderStarting()
{
	if (WaterSceneTask::sm_pSceneTrailList != 0 && WaterSceneTask::sm_uiBuildTrailsFrameId != WaterSceneTask::sm_uiTrailsBuiltFrameId)
	{
		WaterSceneTask::sm_uiTrailsBuiltFrameId = WaterSceneTask::sm_uiBuildTrailsFrameId;
		WaterSceneTask_Platform_WaitForTrails();
	}
	WaterSceneTask_Platform_WaitForWaters();
}

WaterSceneTask::GuardSceneObject::GuardSceneObject()
{
	m_pTask = 0;
	m_passFlags = SlScenePass_Translucent;
	SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	SetLayerMask(SlSceneLayer_Views | SlSceneLayer_Camera);
	static const __m128 s_centre = { 0.0f, 0.0f, 0.0f, 0.0f };
	SlSimdMath::SetW(SlSimdMath::SlVec(s_centre), SlSimdMath::SlVec::Splat(32768.0f)).Store(m_boundingSphere);
	UpdateCullSphere();
}

void WaterSceneTask::GuardSceneObject::GatherRenderables(SlRenderContext&, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_passFlags & flags) != 0 && m_pTask != 0)
	{
		m_frameGathered = SlDisplay::ms_uDisplayFrameID;
		SlSceneSortEntry* entry = list->Add();
		entry->m_depthKey = static_cast<float>((pass != 0 ? -0.0 : 0.0) + 1000000.0);
		entry->m_key[1] = 63;
		entry->m_pEntity = this;
		entry->m_data = 0;
		entry = list->Add();
		entry->m_depthKey = static_cast<float>((pass != 0 ? -0.0 : 0.0) + 1000000.0);
		entry->m_key[1] = 69;
		entry->m_pEntity = this;
		entry->m_data = 1;
	}
}

void WaterSceneTask::GuardSceneObject::Process(SlRenderContext&, unsigned int, unsigned int pass, unsigned int flags)
{
	if ((m_passFlags & flags) != 0 && m_pTask != 0)
	{
		if (pass == 0)
		{
			WaterSceneTask_WaterRenderStarting();
			m_frameFlushed = SlDisplay::ms_uDisplayFrameID;
		}
		else
		{
			m_pTask = 0;
			m_frameFinished = SlDisplay::ms_uDisplayFrameID;
		}
	}
}

SlSceneRef<WaterSceneTask::GuardSceneObject> WaterSceneTask_CreateGuard()
{
	return SlSceneRef<WaterSceneTask::GuardSceneObject>(new (g_SlSceneAllocator.m_pAllocLow(sizeof(WaterSceneTask::GuardSceneObject), 16)) WaterSceneTask::GuardSceneObject());
}

void WaterSceneTask_SetGuard(const SlSceneRef<WaterSceneTask::GuardSceneObject>& guard)
{
	WaterSceneTask::sm_pGuardSceneObject = guard;
}

// the water scene task's default creation parameters: the command counts, the draw mask and the light pass mask
WaterSceneTaskCreationParams::WaterSceneTaskCreationParams()
{
	m_waterCommands = 16;
	m_trailCommands = 16;
	m_drawMask = 0x10000FFF;
	m_lightPassMask = 8;
}

// the settings kept, the frame task queued on the renderer
void WaterSceneTask_InitialiseStatic(const WaterSceneTaskCreationParams* settings)
{
	WaterSceneTask::sm_tParams = *settings;
	SlRenderer::QueueFunctionTask(&WaterSceneTask_InitialiseStatic, 0, 0);
}

// creates the guard entity, adds it to the scene manager and starts the water thread
void WaterSceneTask_InitialiseStatic(SlRenderContext&, void*)
{
	WaterSceneTask_SetGuard(WaterSceneTask_CreateGuard());
	const SlSceneRef<SlSceneEntity> added(WaterSceneTask::sm_pGuardSceneObject);
	SeWindowManager::ms_pSceneManager->AddEntity(added);
	WaterSceneTask_Platform_InitialiseStatic();
}

// sets the camera's view and projection on the context
void SlSceneCamera::Apply(SlRenderContext& context)
{
	SlModelLibrary::SetViewMatrix(context, m_viewMatrix);
	SlSimdMath::SlMatrix4 projection;
	SlCamera::BuildProjectionMatrix(projection, m_pCamera->m_fovY, m_pCamera->m_aspect, m_pCamera->m_near,
		m_pCamera->m_far, m_pCamera->m_projectionType, m_pCamera->m_handedness);
	SlModelLibrary::SetProjectionMatrix(context, projection);
}

void SlSceneTask::SetSceneCamera(const SlSceneRef<SlSceneCamera>& camera)
{
	m_sceneCamera = camera;
}

SlSceneRef<SlSceneCamera> SlSceneTask::GetSceneCamera() const
{
	return m_sceneCamera;
}

void WaterSceneTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	if (sm_pSceneTrailList == 0 && sm_pSceneWaterList == 0)
	{
		sm_pGuardSceneObject->m_pTask = 0;
		return;
	}
	sm_pGuardSceneObject->m_pTask = this;
	const SePtr<SeWindowNode> window(context.m_pWindow);
	if (window->GetLastTask().Get() != 0)
	{
		const SlSceneRef<SlSceneTask> last = window->GetLastTask();
		SetSceneCamera(last->GetSceneCamera());
	}
	if (m_sceneCamera.Get() != 0)
	{
		m_sceneCamera->Apply(context);
	}
	// the lights of the window's last forward task
	unsigned int lights;
	if (window->m_bRenderDeferred == 0)
	{
		lights = window->m_lastTask->m_lightMask;
	}
	else
	{
		lights = static_cast<SlSceneForwardRenderTask*>(window->GetLastTask().Get())->m_lightMask;
	}
	for (unsigned int i = 0; i < manager->GetLightCount(); ++i)
	{
		const SlSceneLight* const light = manager->m_lights[i].Get();
		if (light->m_castShadows != 0 && (light->m_passFlags & sm_tParams.m_lightPassMask) != 0
			&& (light->m_layerMask & lights) != 0)
		{
			sm_vShadowLightColour = SlSimdMath::SlVec(manager->m_lights[i]->m_light->m_colour).m;
			break;
		}
	}
	if (sm_uiBuildTrailsFrameId != SlDisplay::ms_uDisplayFrameID)
	{
		sm_uiBuildTrailsFrameId = SlDisplay::ms_uDisplayFrameID;
		if (sm_pSceneTrailList != 0)
		{
			WaterSceneTask_Platform_StartTrails(context);
			for (const SceneEntityListNode* node = sm_pSceneTrailList; node != 0; node = node->m_pNext)
			{
				if ((sm_tParams.m_drawMask & node->m_pEntity->m_layerMask) != 0)
				{
					WaterSceneTask_Platform_Build(context, static_cast<const WaterTrailSceneObject*>(node->m_pEntity));
				}
			}
			WaterSceneTask_Platform_EndTrails();
		}
	}
	WaterSceneTask_Platform_StartWaters(context, this);
	for (const SceneEntityListNode* node = sm_pSceneWaterList; node != 0; node = node->m_pNext)
	{
		if ((sm_tParams.m_drawMask & node->m_pEntity->m_layerMask) != 0)
		{
			WaterSceneTask_Platform_Build(context, static_cast<const Water13SceneObject*>(node->m_pEntity));
		}
	}
	WaterSceneTask_Platform_EndWaters();
}

SlSceneRef<WaterSceneTask> WaterSceneTask_Create()
{
	return SlSceneRef<WaterSceneTask>(new (g_SlSceneAllocator.m_pAllocLow(sizeof(WaterSceneTask), 16)) WaterSceneTask());
}

// The windows the water draws in. A window gets its own task, listed as waiting; the flush moves it
// between the waiting and the active lists as water comes and goes, on the render thread.
void WaterSceneTask::AddWindow(const SePtr<SeWindowNode>& window)
{
	const SlSceneRef<WaterSceneTask> task = WaterSceneTask_Create();
	task->m_enabled = 0;
	task->m_window.m_pWindow = window.Get();
	task->m_window.m_task = task;
	task->m_window.m_removed = 0;
	sm_tWindowAndTaskListMutex.Lock();
	task->m_window.m_pNext = sm_pInactiveWindowAndTaskList;
	sm_pInactiveWindowAndTaskList = &task->m_window;
	sm_tWindowAndTaskListMutex.Unlock();
}

void WaterSceneTask::RemoveWindow(const SePtr<SeWindowNode>& window)
{
	SeWindowNode* const node = window.Get();
	sm_tWindowAndTaskListMutex.Lock();
	for (WaterSceneTaskWindow* entry = sm_pInactiveWindowAndTaskList; entry != 0; entry = entry->m_pNext)
	{
		if (entry->m_pWindow == node)
		{
			entry->m_removed = 1;
		}
	}
	for (WaterSceneTaskWindow* entry = sm_pActiveWindowAndTaskList; entry != 0; entry = entry->m_pNext)
	{
		if (entry->m_pWindow == node)
		{
			entry->m_removed = 1;
		}
	}
	sm_tWindowAndTaskListMutex.Unlock();
}

// runs the queued water tasks, keeps the entities in the pass the water draws in, and brings the
// windows' tasks up to date
void WaterSceneTask_PostUpdateTask(SlRenderContext&, void*)
{
	WaterManager::ms_pSE_RTTI_SINGLETON->ExecuteWaterTasks();
	WaterManager_FlushScene();
}

// (the original's WaterManager_Flush after its tasks; not in the original as a function of its own: the loop's
// hand-over runs it after each update's block, WaterManager_HandOverBlock)
void WaterManager_FlushScene()
{
	const bool latePass = WaterSceneTask::sm_pSceneWaterList == 0 || WaterSceneTask::sm_pSceneWaterList->m_pEntity->m_passFlags == 4;
	if (latePass != WaterSceneTask::sm_bWaterIsTranslucent)
	{
		const unsigned int passFlags = WaterSceneTask::sm_bWaterIsTranslucent ? 4 : 1;
		for (SceneEntityListNode* node = WaterSceneTask::sm_pSceneWaterList; node != 0; node = node->m_pNext)
		{
			node->m_pEntity->m_passFlags = passFlags;
		}
		for (SceneEntityListNode* node = WaterSceneTask::sm_pSceneTrailList; node != 0; node = node->m_pNext)
		{
			node->m_pEntity->m_passFlags = passFlags;
		}
	}
	WaterSceneTask::sm_tWindowAndTaskListMutex.Lock();
	{
		WaterSceneTaskWindow* previous = 0;
		for (WaterSceneTaskWindow* entry = WaterSceneTask::sm_pActiveWindowAndTaskList; entry != 0; )
		{
			if (entry->m_removed == 0)
			{
				previous = entry;
				entry = entry->m_pNext;
				continue;
			}
			--WaterSceneTask::sm_uiActiveWindowCount;
			WaterSceneTaskWindow* const next = entry->m_pNext;
			if (entry->m_task->m_enabled != 0)
			{
				const SlSceneRef<SlSceneTask> task(entry->m_task);
				(entry->m_pWindow->m_bRenderDeferred != 0 ? entry->m_pWindow->m_pTaskList : entry->m_pWindow->m_pBaseTaskList)->RemoveTask(task);
			}
			entry->m_task = SlSceneRef<WaterSceneTask>();
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				WaterSceneTask::sm_pActiveWindowAndTaskList = next;
			}
			entry = next;
		}
	}
	{
		WaterSceneTaskWindow* previous = 0;
		for (WaterSceneTaskWindow* entry = WaterSceneTask::sm_pInactiveWindowAndTaskList; entry != 0; )
		{
			if (entry->m_removed == 0)
			{
				previous = entry;
				entry = entry->m_pNext;
				continue;
			}
			WaterSceneTaskWindow* const next = entry->m_pNext;
			if (entry->m_task->m_enabled != 0)
			{
				const SlSceneRef<SlSceneTask> task(entry->m_task);
				(entry->m_pWindow->m_bRenderDeferred != 0 ? entry->m_pWindow->m_pTaskList : entry->m_pWindow->m_pBaseTaskList)->RemoveTask(task);
			}
			entry->m_task = SlSceneRef<WaterSceneTask>();
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				WaterSceneTask::sm_pInactiveWindowAndTaskList = next;
			}
			entry = next;
		}
	}
	if (WaterSceneTask::sm_pSceneWaterList == 0 || latePass != WaterSceneTask::sm_bWaterIsTranslucent)
	{
		while (WaterSceneTaskWindow* const entry = WaterSceneTask::sm_pActiveWindowAndTaskList)
		{
			WaterSceneTask::sm_pActiveWindowAndTaskList = entry->m_pNext;
			--WaterSceneTask::sm_uiActiveWindowCount;
			if (entry->m_task->m_enabled != 0)
			{
				{
					const SlSceneRef<SlSceneTask> task(entry->m_task);
					(entry->m_pWindow->m_bRenderDeferred != 0 ? entry->m_pWindow->m_pTaskList : entry->m_pWindow->m_pBaseTaskList)->RemoveTask(task);
				}
				entry->m_task->m_enabled = 0;
			}
			entry->m_pNext = WaterSceneTask::sm_pInactiveWindowAndTaskList;
			WaterSceneTask::sm_pInactiveWindowAndTaskList = entry;
		}
		WaterSceneTask::sm_pGuardSceneObject->m_passFlags = 0;
	}
	if (WaterSceneTask::sm_pSceneWaterList != 0)
	{
		WaterSceneTaskWindow* previous = 0;
		for (WaterSceneTaskWindow* entry = WaterSceneTask::sm_pInactiveWindowAndTaskList; entry != 0; )
		{
			WaterSceneTaskWindow* const current = entry;
			if (entry->m_removed != 0)
			{
				entry = entry->m_pNext;
				current->m_task = SlSceneRef<WaterSceneTask>();
				if (previous != 0)
				{
					previous->m_pNext = entry;
				}
				else
				{
					WaterSceneTask::sm_pInactiveWindowAndTaskList = entry;
				}
			}
			else
			{
				SeWindowNode* const window = entry->m_pWindow;
				if (window->m_bRenderDeferred != 0 && window->m_pTaskList != 0)
				{
					++WaterSceneTask::sm_uiActiveWindowCount;
					entry->m_pWindow->m_pTaskList->AddTaskFront(SlSceneRef<SlSceneTask>(entry->m_task));
				}
				else if (window->m_pBaseTaskList != 0)
				{
					++WaterSceneTask::sm_uiActiveWindowCount;
					entry->m_pWindow->m_pBaseTaskList->AddTaskFront(SlSceneRef<SlSceneTask>(entry->m_task));
				}
				else
				{
					previous = entry;
					entry = entry->m_pNext;
					continue;
				}
				entry->m_task->m_enabled = 1;
				WaterSceneTask::sm_pGuardSceneObject->m_passFlags = WaterSceneTask::sm_bWaterIsTranslucent ? 4 : 1;
				entry = entry->m_pNext;
				if (previous != 0)
				{
					previous->m_pNext = entry;
				}
				else
				{
					WaterSceneTask::sm_pInactiveWindowAndTaskList = entry;
				}
				current->m_pNext = WaterSceneTask::sm_pActiveWindowAndTaskList;
				WaterSceneTask::sm_pActiveWindowAndTaskList = current;
			}
		}
	}
	WaterSceneTask::sm_tWindowAndTaskListMutex.Unlock();
}

// Simulation entities reach the scene manager through render commands
void WaterSceneTask_AddWater(const SlSimdMath::SlMatrix4& matrix, Water13SceneObject* entity)
{
	SlRenderer::ms_tTaskMutex.Lock();
	WaterEntityCommand* const command = static_cast<WaterEntityCommand*>(SlRenderer::TaskQueueAlloc(sizeof(WaterEntityCommand)));
	command->m_pCall = 0;
	command->m_pFunction = &WaterSceneTask_AddWater;
	WaterEntityPlacement* const payload = &command->m_payload;
	command->m_pPayload = payload;
	command->m_size = sizeof(WaterEntityCommand);
	SlSimdMath::CopyMatrix(payload->m_matrix, matrix);
	payload->m_pEntity = entity;
	RenderCommand_Submit(payload);
}

void WaterSceneTask_AddWater(SlRenderContext&, void* data)
{
	const WaterEntityPlacement* const placement = static_cast<const WaterEntityPlacement*>(data);
	Water13SceneObject* const entity = placement->m_pEntity;
	SlSimdMath::CopyMatrix(entity->m_matrix, placement->m_matrix);
	entity->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(entity));
	WaterSceneTask_AddEntity(&WaterSceneTask::sm_pSceneWaterList, entity);
}

// the command holds a reference to the entity until it has run
void WaterSceneTask_UpdateWaterMatrix(const SlSimdMath::SlMatrix4& matrix, Water13SceneObject* entity)
{
	SlSceneRef<Water13SceneObject>::AddRef(entity);
	SlRenderer::ms_tTaskMutex.Lock();
	WaterEntityCommand* const command = static_cast<WaterEntityCommand*>(SlRenderer::TaskQueueAlloc(sizeof(WaterEntityCommand)));
	command->m_pCall = 0;
	command->m_pFunction = &WaterSceneTask_UpdateWaterMatrix;
	WaterEntityPlacement* const payload = &command->m_payload;
	command->m_pPayload = payload;
	command->m_size = sizeof(WaterEntityCommand);
	SlSimdMath::CopyMatrix(payload->m_matrix, matrix);
	payload->m_pEntity = entity;
	RenderCommand_Submit(payload);
}

void WaterSceneTask_UpdateWaterMatrix(SlRenderContext&, void* data)
{
	const WaterEntityPlacement* const placement = static_cast<const WaterEntityPlacement*>(data);
	Water13SceneObject* const entity = placement->m_pEntity;
	SlSimdMath::CopyMatrix(entity->m_matrix, placement->m_matrix);
	entity->UpdateCullSphere();
	SlSceneRef<Water13SceneObject>::Release(entity);
}

void WaterSceneTask_RemoveEntity(SceneEntityListNode** list, void* value)
{
	SceneEntityListNode* previous = 0;
	for (SceneEntityListNode* node = *list; node != 0; node = node->m_pNext)
	{
		if (node->m_pEntity == value)
		{
			if (previous != 0)
			{
				previous->m_pNext = node->m_pNext;
			}
			else
			{
				*list = node->m_pNext;
			}
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(node, 0);
			return;
		}
		previous = node;
	}
}

void WaterSceneTask_RemoveWater(Water13SceneObject* entity)
{
	SlSceneRef<Water13SceneObject>::AddRef(entity);
	SlRenderer::ms_tTaskMutex.Lock();
	WaterEntityCommand* const command = static_cast<WaterEntityCommand*>(SlRenderer::TaskQueueAlloc(sizeof(WaterEntityCommand)));
	command->m_pCall = 0;
	command->m_pFunction = &WaterSceneTask_RemoveWater;
	WaterEntityPlacement* const payload = &command->m_payload;
	command->m_pPayload = payload;
	command->m_size = sizeof(WaterEntityCommand);
	payload->m_pEntity = entity;
	RenderCommand_Submit(payload);
}

// the removal QueueRemove sends: out of the scene and the list, its simulation let go
void WaterSceneTask_RemoveWater(SlRenderContext&, void* data)
{
	Water13SceneObject* const entity = static_cast<const WaterEntityPlacement*>(data)->m_pEntity;
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(entity));
	WaterSceneTask_RemoveEntity(&WaterSceneTask::sm_pSceneWaterList, entity);
	entity->SetRenderable(SlResPtr<Water13Renderable>());
	SlSceneRef<Water13SceneObject>::Release(entity);
}

int WaterSceneTask::Id() const  // 0x0045FF00
{
	return WaterSceneTask::ClassId();
}

void WaterSceneTask_PostUpdate()
{
	SlRenderer::QueueFunctionTask(&WaterSceneTask_PostUpdateTask, 0, 0);
}

// the scene object (referenced) queued to begin / end on the render thread
void WaterSceneTask_ActivateRenderWater(SlSceneObject* object)
{
	SlSceneRef<SlSceneObject>::AddRef(object);
	SlRenderer::QueueFunctionTask(&WaterSceneTask_ActivateRenderWater, object, 0);
}

void WaterSceneTask_DeactivateRenderWater(SlSceneObject* object)
{
	SlSceneRef<SlSceneObject>::AddRef(object);
	SlRenderer::QueueFunctionTask(&WaterSceneTask_DeactivateRenderWater, object, 0);
}
