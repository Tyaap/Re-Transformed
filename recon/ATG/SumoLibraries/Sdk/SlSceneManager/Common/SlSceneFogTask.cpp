#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlSceneFogTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResPtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"  // FindResourceByHash
#include "SlSceneTask.h"
#include "SlSceneManager.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/SlStringT.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSamplerState.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include <new>
#include <math.h>

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;
}

// a scene task named "Fog" with no inputs and no material
SlSceneFogTask::SlSceneFogTask()
{
	m_name = "Fog";
}

int SlSceneFogTask::Id() const  // 0x0064B790
{
	return ClassId();
}

int SlSceneFogTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneFogTask::Id()) || id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// the first two inputs and the material dropped when the last reference goes
void SlSceneFogTask::OnRefCount0()
{
	m_gBuffer.Reset();
	m_depth.Reset();
	m_material.Reset();
}

void SlSceneFogTask::Init(SlRenderContext&, const TexturePtr& colour, const TexturePtr& depth, const TexturePtr& extra, const TexturePtr& target)
{
	m_gBuffer = colour;
	m_depth = depth;
	m_colour = extra;
	m_material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<13>::Calc("fog.material",
		kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderState.m_masks[0] |= SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_bits.m_depthEnable = 0;
	m_renderState.m_bits2.m_depthEnable = 0;
	m_renderState.m_bits.m_depthWriteEnable = 0;
	m_renderState.m_bits2.m_depthWriteEnable = 0;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_clear.m_flags = 0;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

// each input takes the next one (all ending empty) and the target is dropped
void SlSceneFogTask::ReleaseRenderTargetsForResize()
{
	m_colour = TexturePtr();
	m_depth = m_colour;
	m_gBuffer = m_depth;
	m_renderTarget.m_colour[0].m_texture = TexturePtr();
}

void SlSceneFogTask::SetTargets(SlRenderContext&, const TexturePtr& colour, const TexturePtr& depth, const TexturePtr& extra, const TexturePtr& target)
{
	m_gBuffer = colour;
	m_depth = depth;
	m_colour = extra;
	m_renderTarget.m_colour[0].m_texture = target;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}

// The fog pass (when the fog is on, m_fogParams.z): the three inputs bound with
// clamped linear sampling, the depth reconstruction constants (far / (far - near),
// -near * far / (far - near) and the two half-angle tangents) and, with height fog, the inverse
// view-projection; then one quad over the target with the material's pass (1 more for height
// fog, 2 more for the forward renderer).
void SlSceneFogTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	if (context.m_fogParams.Z() == 0.0f)
	{
		return;
	}
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	m_material.Get()->SetTexture(context, 0, &m_depth);
	m_material.Get()->SetSamplerState(context, 0, sampler);
	m_material.Get()->SetTexture(context, 1, &m_gBuffer);
	m_material.Get()->SetSamplerState(context, 1, sampler);
	m_material.Get()->SetTexture(context, 2, &m_colour);
	m_material.Get()->SetSamplerState(context, 2, sampler);
	SlCamera* const camera = m_sceneCamera->m_pCamera.Get();
	const float fovY = camera->GetFovY();
	const float fovX = camera->m_fovY;
	const float tanY = tan(fovY * 0.5f);
	const float tanX = tan(fovX * 0.5f);
	SlConstantBuffer* const buffer = m_material.Get()->m_pConstantBuffers[0];
	const float cameraNear = camera->m_near;
	const float cameraFar = camera->m_far;
	const float range = cameraFar - cameraNear;
	float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
	if (constants != 0)  // not in the original: the test, here and below
	{
		constants[0] = cameraFar / range;
		constants[1] = (-cameraNear * cameraFar) / range;
		constants[2] = tanY;
		constants[3] = tanX;
	}
	const bool heightFog = context.m_groundFog.Z() > 1e-06f;
	if (heightFog && constants != 0)
	{
		SlSimdMath::SlMatrix4A inverse;
		SlSimdMath::Inverse(SlSimdMath::SlMat(context.m_viewProjection)).Store(inverse);
		SlMatrix4_StoreTransposed(constants + 4, inverse.AsMatrix4());
	}
	m_material.Get()->UnlockConstants(0);
	const unsigned int pass = SlRenderer_IsDeferredShading() == 0 ? heightFog + 2 : heightFog;
	m_material.Get()->Set(context, pass, 0);
	{
		SlTempPrimitiveCreationParams params;
		params.m_vertexCount = 4;
		params.m_indexCount = 6;
		params.m_declaration = manager->m_vertexDeclaration;
		SlTempPrimitive primitive;
		primitive.Create(context, params);
		float* vertices;
		unsigned short* indices;
		SlTempPrimitive_Platform* const platform = &primitive.m_platform;
		platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
		vertices[0] = -1.0f - 1.0f / static_cast<float>(m_viewport.m_width);
		vertices[1] = 1.0f / static_cast<float>(m_viewport.m_height) + 1.0f;
		vertices[2] = 0.0f;
		vertices[3] = 0.0f;
		vertices[4] = 0.0f;
		vertices[5] = -1.0f - 1.0f / static_cast<float>(m_viewport.m_width);
		vertices[6] = 1.0f / static_cast<float>(m_viewport.m_height) - 1.0f;
		vertices[7] = 0.0f;
		vertices[8] = 0.0f;
		vertices[9] = 1.0f;
		vertices[10] = 1.0f - 1.0f / static_cast<float>(m_viewport.m_width);
		vertices[11] = 1.0f / static_cast<float>(m_viewport.m_height) + 1.0f;
		vertices[12] = 0.0f;
		vertices[13] = 1.0f;
		vertices[14] = 0.0f;
		vertices[15] = 1.0f - 1.0f / static_cast<float>(m_viewport.m_width);
		vertices[16] = 1.0f / static_cast<float>(m_viewport.m_height) - 1.0f;
		vertices[17] = 0.0f;
		vertices[18] = 1.0f;
		vertices[19] = 1.0f;
		indices[0] = 0;
		indices[1] = 1;
		indices[2] = 2;
		indices[3] = 2;
		indices[4] = 1;
		indices[5] = 3;
		platform->End(context);
		m_material.Get()->Unset(context);
		SlRenderStateManager::PopState(context, 1);
		SlRenderer::PopViewport(context);
		SlDisplay::EndScene(context, 0);
	}
}
