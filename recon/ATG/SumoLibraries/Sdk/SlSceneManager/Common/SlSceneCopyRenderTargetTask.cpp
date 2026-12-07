#include "SlRender/Common/SlMaterial2.h"
#include "SlSceneCopyRenderTargetTask.h"
#include "SlSceneManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResPtr.h"
#include "SlSamplerState.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"  // FindResourceByHash
#include <new>
#include "SlSceneTask.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlMaterial2.h"

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;
	typedef SlResPtr<SlMaterial2> MaterialPtr;
}

// a scene task named "SceneCopy" with no material yet
SlSceneCopyRenderTargetTask::SlSceneCopyRenderTargetTask()
{
	m_name = "SceneCopy";
}

int SlSceneCopyRenderTargetTask::Id() const  // 0x0064AC60
{
	return ClassId();
}

int SlSceneCopyRenderTargetTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSceneCopyRenderTargetTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// the material dropped when the last reference goes
void SlSceneCopyRenderTargetTask::OnRefCount0()
{
	m_material.Reset();
}

void SlSceneCopyRenderTargetTask::ReleaseRenderTargetsForResize()
{
	m_renderTarget.m_colour[0].m_texture.Reset();
	m_material.Reset();
}

// The source drawn over the target with the copy material: one quad, its corners moved half a
// texel.
void SlSceneCopyRenderTargetTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	{
		SlTempPrimitiveCreationParams params;
		params.m_vertexCount = 4;
		params.m_indexCount = 6;
		params.m_material = m_material;
		params.m_declaration = manager->m_vertexDeclaration;
		SlTempPrimitive primitive;
		primitive.Create(context, params);
		float* vertices = 0;
		unsigned short* indices = 0;
		SlTempPrimitive_Platform* const platform = &primitive.m_platform;
		platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
		// (every value is written on its own, the half-texel offsets in double)
		vertices[0] = -1.0f - 0.5f / static_cast<float>(m_viewport.m_width);
		vertices[1] = 0.5f / static_cast<float>(m_viewport.m_height) + 1.0f;
		vertices[2] = 0.0f;
		vertices[3] = 0.0f;
		vertices[4] = 0.0f;
		vertices[5] = -1.0f - 0.5f / static_cast<float>(m_viewport.m_width);
		vertices[6] = 0.5f / static_cast<float>(m_viewport.m_height) - 1.0f;
		vertices[7] = 0.0f;
		vertices[8] = 0.0f;
		vertices[9] = 1.0f;
		vertices[10] = 1.0f - 0.5f / static_cast<float>(m_viewport.m_width);
		vertices[11] = 0.5f / static_cast<float>(m_viewport.m_height) + 1.0f;
		vertices[12] = 0.0f;
		vertices[13] = 1.0f;
		vertices[14] = 0.0f;
		vertices[15] = 1.0f - 0.5f / static_cast<float>(m_viewport.m_width);
		vertices[16] = 0.5f / static_cast<float>(m_viewport.m_height) - 1.0f;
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
		SlRenderStateManager::PopState(context, 1);
		SlRenderer::PopViewport(context);
		SlDisplay::EndScene(context, 0);
	}
}

// The target (render state: depth off; no clear), the viewport and scissor over it, and the copy
// material reading the source with clamped linear sampling.
void SlSceneCopyRenderTargetTask::Init(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target)
{
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderState.m_masks[0] |= 0x3C000000;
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
	const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<26>::Calc("copyrendertarget.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	MaterialPtr& material = m_material;
	{
		const MaterialPtr made = SlMaterial2_Allocate();
		material = made;
	}
	material.Get()->Instance(context, found);
	material.Get()->SetTexture(context, 0, &source);
	SlSamplerState sampler;
	sampler.SetMinFilter(1);
	sampler.SetMagFilter(1);
	sampler.SetMipFilter(1);
	material.Get()->SetSamplerState(context, 0, sampler);
}

void SlSceneCopyRenderTargetTask::SetTargets(SlRenderContext& context, const TexturePtr& source, const TexturePtr& target)
{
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
	MaterialPtr& material = m_material;
	if (material.Get() == 0)
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<26>::Calc("copyrendertarget.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		{
			const MaterialPtr made = SlMaterial2_Allocate();
			material = made;
		}
		material.Get()->Instance(context, found);
		material.Get()->SetTexture(context, 0, &source);
		SlSamplerState sampler;
		sampler.SetMinFilter(1);
		sampler.SetMagFilter(1);
		sampler.SetMipFilter(1);
		material.Get()->SetSamplerState(context, 0, sampler);
	}
	material.Get()->SetTexture(context, 0, &source);
}
