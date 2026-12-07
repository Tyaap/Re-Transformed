#include "SlModel/Common/SlPvsData.h"
#include "SlSceneEntity.h"
#include "SlSceneManager.h"
#include "SlSceneTask.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlSceneSortList.h"
#include "SlSceneSphereTree.h"
#include "SlCore/Common/SlDebug.h"

// The plain pass: its target, viewport and state, then whatever the camera sees, sorted and drawn; no lights.

int SlSceneEntity::IsVisibleIn(SlRenderContext& context) const
{
	const SlPvsData* const grid = g_SeVisibilityData;
	if (grid == 0)
	{
		return -1;
	}
	const unsigned short cell = m_cell;
	if (cell == 0)
	{
		return -1;
	}
	const int viewport = context.m_viewport;
	const int index = cell - 1;
	int visible = -1;
	if (viewport != -1 && index != -1 && grid->m_visibilityOff == 0)
	{
		visible = grid->m_pVisibilityBits[grid->m_wordsPerViewport * viewport + (index >> 5)] & (1 << (index & 0x1F));
	}
	return visible;
}

void SlSceneTask::VisibilityCallback(SlRenderContext& context, const SlSimdMath::SlMatrix4&, SlCullSphere*, SlSceneEntity* entity, SlSceneViewState state)
{
	if (entity->IsVisibleIn(context) != 0)
	{
		entity->m_viewState = state;
		SlSceneManager* const manager = m_pSceneManager;
		if (manager->m_entityCount < manager->m_entityCapacity)
		{
			manager->m_pEntities[manager->m_entityCount] = entity;
			++manager->m_entityCount;
		}
	}
}

// The scene task's class id (allocated on first use from the global counter, as for every scene
// task) and Is: its own id or its base's (SlSceneRtti, the id).

int SlSceneTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

void SlSceneTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	m_pSceneManager = manager;
	manager->SetCullMatrix(0);
	manager->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum, static_cast<SlSceneSphereTreeCallback*>(this));
	manager->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, m_modelMask, m_gatherFlags, 0);
	SlSceneSortList* const list = manager->m_pSortList;
	if (list->m_count != 0)
	{
		if (list->m_count >= list->m_capacity)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h", 0x9A);
			SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
		}
		list->m_platform.Sort();
		for (unsigned int i = 0; i < list->m_count; ++i)
		{
			SlSceneSortEntry* const entry = list->GetSorted(i);
			entry->m_pEntity->Process(context, m_renderMode, entry->m_data, m_modelMask);
		}
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// the name, the camera and the targets are released by their own destructors
SlSceneTask::~SlSceneTask()
{
}

// the texture of one of the four colour targets
void SlSceneTask::SetColourTexture(unsigned int index, const SlResPtr<SlTexture>& texture)
{
	if (index < 4)
	{
		m_renderTarget.m_colour[index].m_texture = texture;
	}
}

int SlSceneTask::Id() const
{
	return SlSceneTask::ClassId();
}

SlSceneTask::SlSceneTask() : m_renderMode(0), m_modelMask(0xFFFFFFFF), m_gatherFlags(0), m_enabled(1), m_name("SlSceneTask")
{
}
