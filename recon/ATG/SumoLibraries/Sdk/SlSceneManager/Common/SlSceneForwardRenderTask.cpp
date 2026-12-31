#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlLight.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlSceneForwardRenderTask.h"
#include "SlSceneLight.h"
#include "SlSceneManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSamplerState.h"
#include "SlSceneManager.inl"
#include "SlSceneSortList.h"
#include "SlSceneSphereTree.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "SlSceneTask.h"
#include "SlCore/Common/SlDebug.h"
#include <new>

// A scene task named "ForwardRender": the visible models drawn with the lights on the task's light
// mask.

SlSceneForwardRenderTask::SlSceneForwardRenderTask()
{
	SlStringT<char>::IntAssign(m_name, "ForwardRender", SlStringT<char>::IntGetLength("ForwardRender"));
	m_lightMask = 0;
}

int SlSceneForwardRenderTask::Id() const  // 0x006372F0
{
	return ClassId();
}

int SlSceneForwardRenderTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneForwardRenderTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// The forward pass: the target cleared, the camera set, the visible models gathered and sorted. The
// ambient is the sum of the first light list; the lights of the second are set with those casting
// shadows first. Each renderable draws in the mode after the lights used, with the task's texture
// (clamped) on sampler 6 for the pass.
void SlSceneForwardRenderTask::Process(SlRenderContext& context, SlSceneManager* manager)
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
	if (manager->SetCullMatrix(&context.m_vpFrustum))
	{
		manager->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum, this);
	}
	manager->GatherRenderables(context, m_sceneCamera.Get()->m_gatherMask, m_modelMask, m_gatherFlags, 0);
	SlSceneSortList* const list = manager->m_pSortList;
	if (list->m_count != 0)
	{
		if (list->m_capacity <= list->m_count)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h", 154);
			SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
		}
		list->m_platform.Sort();

		SlSimdMath::SlVector4 ambient;
		SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(ambient);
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

		if (m_sampler6Texture.Get() != 0)
		{
			SlSamplerState state;
			state.SetMinFilter(SlTextureFilter_Linear);
			state.SetMagFilter(SlTextureFilter_Linear);
			state.SetMipFilter(SlTextureFilter_Linear);
			state.SetDepthCompare(1);
			SlRenderer_SetSampler(context, 6, &state, &m_sampler6Texture);
		}
		for (unsigned int i = 0; i < list->m_count; ++i)
		{
			SlSceneSortEntry* const entry = list->GetSorted(i);
			entry->m_pEntity->Process(context, m_renderMode + lightsUsed, entry->m_data, m_modelMask);
		}
		if (m_sampler6Texture.Get() != 0)
		{
			SlSamplerState state;
			state.SetDepthCompare(0);
			SlResPtr<SlTexture> none;
			SlRenderer_SetSampler(context, 6, &state, &none);
		}
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// drops both render targets (assigns an empty pointer to each)
void SlSceneForwardRenderTask::ReleaseRenderTargetsForResize()
{
	m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>();
	m_renderTarget.m_depth = SlResPtr<SlTexture>();
}

void SlSceneForwardRenderTask::SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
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

// draws into the given colour target (flags 3) and depth target with the models of the mask
// 0x1C, gather flags 1, blending off and the colour, depth and stencil state bits as the forward
// render-all task sets them, nothing cleared, and the viewport and scissor over the colour texture.
void SlSceneForwardRenderTask::InitForDeferredShading(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_modelMask = SlScenePass_Translucent | SlScenePass_Light | SlScenePass_ForceForward;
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
