#include "SlRender/Common/SlConstantBuffer.h"
#include "SlScenePassThroughTask.h"
#include "SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneTask.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSamplerState.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include <new>

class SlSceneManager;

namespace
{
	typedef SlResPtr<SlTexture> PassTexturePtr;
	typedef SlResPtr<SlMaterial2> PassMaterialPtr;
}

void SlScenePassThroughTask::SetAlphaBlend(unsigned int blend)
{
	m_blend = blend;
}

// The source copied onto the target through the pass-through material (the target's half-texel offset
// in the constants), alpha blended when the task is set to.
void SlScenePassThroughTask::Process(SlRenderContext& context, SlSceneManager*)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &m_source);
	m_material->SetSamplerState(context, 0, sampler);
	float* const constants = m_material->LockConstants(context, 0);
	int width;
	int height;
	m_renderTarget.m_colour[0].m_texture->m_platform.GetRenderSize(&width, &height);
	constants[0] = 0.5f / static_cast<float>(width);
	constants[1] = 0.5f / static_cast<float>(height);
	constants[2] = 0.0f;
	constants[3] = 0.0f;
	m_material->UnlockConstants(0);
	m_material->Set(context, 0, 0);
	SlRenderState state;
	state.m_masks[0] = SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	if (m_blend != 0)
	{
		state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable |
			SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
		state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
		state.m_bits2.m_blendEnable = 0;
		state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
		state.m_bits2.m_srcBlend = 0;
		state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
		state.m_bits2.m_destBlend = 0;
		state.m_bits.m_depthEnable = 0;
		state.m_bits2.m_depthEnable = 0;
		state.m_bits.m_depthWriteEnable = 0;
		state.m_bits2.m_depthWriteEnable = 0;
		state.m_bits.m_cullCounterClockwise = 1;
		state.m_bits2.m_cullCounterClockwise = 0;
		state.m_bits.m_cullEnable = 1;
		state.m_bits2.m_cullEnable = 0;
	}
	SlRenderStateManager::PushState(context, state, 1);
	m_quad->Draw(context);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// the source, material and quad dropped when the last reference goes
void SlScenePassThroughTask::OnRefCount0()
{
	m_source.Reset();
	m_material.Reset();
	m_quad.Reset();
	m_source.Reset();
}

// before a resize the source and the target are dropped
void SlScenePassThroughTask::ReleaseRenderTargetsForResize()
{
	m_source = SlResPtr<SlTexture>();
	m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>();
}

void SlScenePassThroughTask::SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& source, const SlResPtr<SlTexture>& target)
{
	m_source = source;
	m_renderTarget.m_colour[0].m_texture = target;
}

// a scene task named "PassthroughTask", not blending, with nothing made yet
SlScenePassThroughTask::SlScenePassThroughTask()
{
	m_blend = 0;
	m_name = "PassthroughTask";
}

SlScenePassThroughTask::~SlScenePassThroughTask()
{
	m_material.Reset();
}

int SlScenePassThroughTask::Id() const  // 0x00642A70
{
	return ClassId();
}

int SlScenePassThroughTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlScenePassThroughTask::Id()) || id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// The source and the target, the quad, the pass-through material and the viewport and scissor
// over the target.
void SlScenePassThroughTask::Init(SlRenderContext& context, const PassTexturePtr& source, const PassTexturePtr& target)
{
	m_source = source;
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_colour[0].m_flags = 0;
	m_quad = CreateScreenQuad(context);
	m_material = SlMaterial2_Allocate();
	{
		const PassMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(FnvHashString("passthrough.material"),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		m_material->Instance(context, found);
	}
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
