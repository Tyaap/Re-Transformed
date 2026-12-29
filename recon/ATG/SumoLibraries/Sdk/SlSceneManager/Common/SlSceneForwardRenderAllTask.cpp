#include "SlSceneForwardRenderAllTask.h"
#include "SlSceneTask.h"
#include "SlSceneManager.inl"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlTexture.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlLight.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlSceneLight.h"
#include "SlSceneManager.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneModel.h"
#include "SlSceneSortList.h"
#include "SlSceneSphereTree.h"
#include "SlCore/Common/SlDebug.h"
#include <new>
#include <malloc.h>

namespace
{
	const char* const kSortListFile = "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h";
}

unsigned int g_SlSceneForwardRenderAll_Passes = 7u;  // 0x00B192E8 (7: all three passes)

SlSceneForwardRenderAllTask::SlSceneForwardRenderAllTask()
{
	m_name = "ForwardRenderAll";
	m_lightMask = 0;
}

int SlSceneForwardRenderAllTask::Id() const  // 0x00637B00
{
	return ClassId();
}

int SlSceneForwardRenderAllTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneForwardRenderAllTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// The task draws into a colour texture and a depth texture, its viewport and scissor covering the colour.
void SlSceneForwardRenderAllTask::SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_renderTarget.m_colour[0].m_texture = colour;
	m_renderTarget.m_depth = depth;
	int width;
	int height;
	colour->m_platform.GetSize(&width, &height);
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

void SlSceneForwardRenderAllTask::Init(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth,
	const SlResPtr<SlTexture>&)
{
	m_modelMask = SlScenePass_Opaque | SlScenePass_AlphaTest | SlScenePass_Translucent | SlScenePass_Light | SlScenePass_ForceForward;
	m_renderTarget.m_colour[0].m_texture = colour;
	m_renderTarget.m_colour[0].m_flags = 2;
	m_renderTarget.m_depth = depth;
	m_gatherFlags = 2;
	m_renderState.m_masks[0] |= SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_values2[0] &= ~(SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable);
	m_renderState.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	m_renderState.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_clear.m_flags = kClear_Depth | kClear_Stencil;
	int width;
	int height;
	colour->m_platform.GetSize(&width, &height);
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

// The forward pass over everything: the target cleared, the camera set, the visible models and
// the manager's unlit entities gathered and sorted. The ambient is the sum of the first light
// list; the lights of the second are set with those casting shadows first. Unlit renderables
// draw with no ambient and no lights. The sorted list is drawn twice - the renderables of
// passes 0x11 as pass 1, then those of pass 2 as pass 2 - with runs of instances of one model
// batched into the task's instance records; then the models of pass 4 are gathered and drawn.
// Each pass only when the pass mask has its bit.
void SlSceneForwardRenderAllTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	using SlSimdMath::SlVec;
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
	manager->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum, this);
	manager->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, m_modelMask, m_gatherFlags, 0);

	SlSceneSortList* const list = manager->m_pSortList;
	const unsigned int gatherMask = m_sceneCamera.Get()->m_gatherMask;
	for (unsigned int i = 0; i < manager->m_unlitCount; ++i)
	{
		SlSceneEntity* const entity = manager->m_unlitEntities[i];
		if (gatherMask != 0 && (entity->m_layerMask & gatherMask) != 0)
		{
			entity->m_viewState = SlSceneViewState_Intersecting;
			entity->GatherRenderables(context, m_modelMask, m_gatherFlags, list);
		}
	}
	if (list->m_count != 0)
	{
		if (list->m_capacity <= list->m_count)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kSortListFile, 154);
			SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
		}
		list->m_platform.Sort();

		SlSimdMath::SlVector4 ambient;
		ambient = g_SlVector4_Zero;
		for (unsigned int i = 0; i < manager->GetType1LightCount(); ++i)
		{
			const SlSceneRef<SlSceneLight> light = manager->m_type1Lights[i];
			if ((m_modelMask & light->m_passFlags) != 0 && m_lightMask != 0 && (light->m_layerMask & m_lightMask) != 0)
			{
				(SlVec(light->m_light.Get()->m_colour) + SlVec(ambient)).Store(ambient);
			}
		}
		SlModelLibrary::SetAmbient(context, ambient);

		unsigned int lightsUsed = 0;  // (the limit is not in the original: the lighting buffer has room for eight)
		for (unsigned int i = 0; i < manager->GetLightCount() && lightsUsed < SlModelLibrary::kMaxLights; ++i)
		{
			const SlSceneRef<SlSceneLight> light = manager->m_lights[i];
			if ((m_modelMask & light->m_passFlags) != 0 && m_lightMask != 0 && (light->m_layerMask & m_lightMask) != 0 && light->m_castShadows != 0)
			{
				SlModelLibrary::SetLight(context, light->m_matrix, lightsUsed, light->m_light.Get());
				++lightsUsed;
			}
		}
		for (unsigned int i = 0; i < manager->GetLightCount() && lightsUsed < SlModelLibrary::kMaxLights; ++i)
		{
			const SlSceneRef<SlSceneLight> light = manager->m_lights[i];
			if ((m_modelMask & light->m_passFlags) != 0 && m_lightMask != 0 && (light->m_layerMask & m_lightMask) != 0 && light->m_castShadows == 0)
			{
				SlModelLibrary::SetLight(context, light->m_matrix, lightsUsed, light->m_light.Get());
				++lightsUsed;
			}
		}

		SlSceneEntity** const instances = static_cast<SlSceneEntity**>(_alloca(512 * sizeof(SlSceneEntity*)));
		unsigned int unlit = 0;
		unsigned int lightOffset = lightsUsed;

		// pass 1: the renderables of passes 0x11
		unsigned int next = 0;
		while (next < list->m_count)
		{
			const SlSceneSortEntry* entry = list->GetSorted(next);
			SlSceneEntity* const renderable = entry->m_pEntity;
			if (renderable->m_renderMask == 0)
			{
				if (unlit == 0)
				{
					lightOffset = 0;
					SlModelLibrary::SetAmbient(context, g_SlVector4_Zero);
					unlit = 1;
				}
			}
			else if (unlit != 0)
			{
				unlit = 0;
				lightOffset = lightsUsed;
				SlModelLibrary::SetAmbient(context, ambient);
			}
			if (renderable->Is(SlSceneModel::ClassId()) == 0 || renderable->NeedsProcess() != 0)
			{
				if ((renderable->m_passFlags & (SlScenePass_Opaque | SlScenePass_ForceForward)) != 0 && (g_SlSceneForwardRenderAll_Passes & SlScenePass_Opaque) != 0)
				{
					renderable->Process(context, m_renderMode + lightOffset, entry->m_data, 1);
				}
				++next;
				continue;
			}
			const unsigned int keyLow = entry->m_key[0];
			const unsigned int keyHigh = entry->m_key[1];
			unsigned int count = 0;
			while (count < 512)
			{
				if ((entry->m_pEntity->m_passFlags & (SlScenePass_Opaque | SlScenePass_ForceForward)) != 0)
				{
					instances[count++] = entry->m_pEntity;
				}
				++next;
				if (next >= list->m_count)
				{
					break;
				}
				entry = &list->m_pEntries[list->m_pIndices[next]];
				if (entry->m_key[0] != keyLow || entry->m_key[1] != keyHigh)
				{
					break;
				}
			}
			if (count != 0)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					const SlSceneModel* const instance = static_cast<const SlSceneModel*>(instances[i]);
					SlModelWorkInstance& record = m_instances[i];
					SlSimdMath::CopyMatrix(record.m_matrix, instance->m_matrix);
					record.m_cull = static_cast<unsigned short>(instance->m_viewState);
					record.m_mask = 1;
					record.m_selectorWord = instance->m_lod;
				}
				const SlResPtr<SlModel> model = static_cast<SlSceneModel*>(instances[0])->GetModel();
				if ((g_SlSceneForwardRenderAll_Passes & SlScenePass_Opaque) != 0)
				{
					model->m_platform.RenderInstances(context, count, m_instances, m_renderMode + lightOffset);
				}
			}
		}

		// pass 2: the renderables of pass 2
		next = 0;
		while (next < list->m_count)
		{
			const SlSceneSortEntry* entry = list->GetSorted(next);
			SlSceneEntity* const renderable = entry->m_pEntity;
			if (renderable->m_renderMask == 0)
			{
				if (unlit == 0)
				{
					lightOffset = 0;
					SlModelLibrary::SetAmbient(context, g_SlVector4_Zero);
					unlit = 1;
				}
			}
			else if (unlit != 0)
			{
				unlit = 0;
				lightOffset = lightsUsed;
				SlModelLibrary::SetAmbient(context, ambient);
			}
			if (renderable->Is(SlSceneModel::ClassId()) == 0 || renderable->NeedsProcess() != 0)
			{
				if ((renderable->m_passFlags & SlScenePass_AlphaTest) != 0 && (g_SlSceneForwardRenderAll_Passes & SlScenePass_AlphaTest) != 0)
				{
					renderable->Process(context, m_renderMode + lightOffset, entry->m_data, 2);
				}
				++next;
				continue;
			}
			const unsigned int keyLow = entry->m_key[0];
			const unsigned int keyHigh = entry->m_key[1];
			unsigned int count = 0;
			while (count < 512)
			{
				if ((entry->m_pEntity->m_passFlags & SlScenePass_AlphaTest) != 0)
				{
					instances[count++] = entry->m_pEntity;
				}
				++next;
				if (next >= list->m_count)
				{
					break;
				}
				entry = &list->m_pEntries[list->m_pIndices[next]];
				if (entry->m_key[0] != keyLow || entry->m_key[1] != keyHigh)
				{
					break;
				}
			}
			if (count != 0)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					const SlSceneModel* const instance = static_cast<const SlSceneModel*>(instances[i]);
					SlModelWorkInstance& record = m_instances[i];
					SlSimdMath::CopyMatrix(record.m_matrix, instance->m_matrix);
					record.m_cull = static_cast<unsigned short>(instance->m_viewState);
					record.m_mask = 2;
					record.m_selectorWord = instance->m_lod;
				}
				const SlResPtr<SlModel> model = static_cast<SlSceneModel*>(instances[0])->GetModel();
				if ((g_SlSceneForwardRenderAll_Passes & SlScenePass_AlphaTest) != 0)
				{
					model->m_platform.RenderInstances(context, count, m_instances, m_renderMode + lightOffset);
				}
			}
		}

		// pass 4: the models of pass 4 gathered and drawn one by one
		manager->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, 4, 1, 0);
		if (list->m_capacity <= list->m_count)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kSortListFile, 154);
			SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
		}
		list->m_platform.Sort();
		for (unsigned int i = 0; i < list->m_count; ++i)
		{
			const SlSceneSortEntry* const entry = list->GetSorted(i);
			SlSceneEntity* const renderable = entry->m_pEntity;
			if (renderable->m_renderMask == 0)
			{
				if (unlit == 0)
				{
					lightOffset = 0;
					SlModelLibrary::SetAmbient(context, g_SlVector4_Zero);
					unlit = 1;
				}
			}
			else if (unlit != 0)
			{
				lightOffset = lightsUsed;
				unlit = 0;
				SlModelLibrary::SetAmbient(context, ambient);
			}
			if ((renderable->m_passFlags & SlScenePass_Translucent) != 0 && (g_SlSceneForwardRenderAll_Passes & SlScenePass_Translucent) != 0)
			{
				renderable->Process(context, m_renderMode + lightOffset, entry->m_data, 4);
			}
		}
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}
