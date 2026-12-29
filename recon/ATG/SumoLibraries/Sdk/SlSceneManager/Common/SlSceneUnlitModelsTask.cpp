#include "SlSceneTask.h"
#include "SlSceneUnlitModelsTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResPtr.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlSceneManager.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneEntity.h"
#include "SlSceneSortList.h"
#include "SlCore/Common/SlDebug.h"
#include <new>

// a scene task named "UnlitModels"
SlSceneUnlitModelsTask::SlSceneUnlitModelsTask()
{
	m_name = "UnlitModels";
}

int SlSceneUnlitModelsTask::Id() const  // 0x0064D240
{
	return ClassId();
}

int SlSceneUnlitModelsTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneUnlitModelsTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

void SlSceneUnlitModelsTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlSceneSortList* const list = manager->m_pSortList;
	list->m_highWater = list->m_highWater > list->m_count ? list->m_highWater : list->m_count;
	list->m_count = 0;
	list->m_overflow = 0;
	const unsigned int layers = m_sceneCamera.Get()->m_gatherMask;
	for (unsigned int i = 0; i < manager->m_unlitCount; ++i)
	{
		SlSceneEntity* const entity = manager->m_unlitEntities[i];
		if (layers != 0 && (entity->m_layerMask & layers) == layers)
		{
			entity->m_viewState = SlSceneViewState_Intersecting;
			entity->GatherRenderables(context, m_modelMask, m_gatherFlags, list);
		}
	}
	if (list->m_count != 0)
	{
		if (list->m_count >= list->m_capacity)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h", 154);
			SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_capacity + list->m_overflow);
		}
		list->m_platform.Sort();
		for (unsigned int i = 0; i < list->m_count; ++i)
		{
			const SlSceneSortEntry* const entry = &list->m_pEntries[list->m_pIndices[i]];
			entry->m_pEntity->Process(context, m_renderMode, entry->m_data, m_modelMask);
		}
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// drops both render targets (assigns an empty pointer to each)
void SlSceneUnlitModelsTask::ReleaseRenderTargetsForResize()
{
	m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>();
	m_renderTarget.m_depth = SlResPtr<SlTexture>();
}

void SlSceneUnlitModelsTask::SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_renderTarget.m_colour[0].m_texture = colour;
	m_renderTarget.m_depth = depth;
	// the texture's full words, stored as the viewport's halves
	const unsigned int width = colour->m_width;
	const unsigned int height = colour->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = width;
	m_viewport.m_height = height;
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = width;
	m_viewport.m_scissorHeight = height;
}

// The task for the deferred renderer: the colour and depth targets, the pass (0x10) and model
// flags, blending off and the colour, depth and stencil state bits as the deferred lighting
// leaves them, and the viewport and scissor over the colour target.
void SlSceneUnlitModelsTask::InitForDeferredShading(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_modelMask = SlScenePass_ForceForward;
	m_renderTarget.m_colour[0].m_texture = colour;
	m_renderTarget.m_colour[0].m_flags = 3;
	m_renderTarget.m_depth = depth;
	m_gatherFlags = 1;
	m_renderState.m_masks[0] |= SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_values2[0] &= ~(SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable);
	m_renderState.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	m_renderState.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_clear.m_flags = 0;
	const unsigned int height = colour->m_height;
	const unsigned int width = colour->m_width;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}
