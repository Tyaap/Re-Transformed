#include "SlSceneCamera.h"
#include "SlScenePSSMMaskTask.h"
#include "SlScenePSSMTask.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlResPtr.h"
#include "SlSamplerState.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlTexture.inl"
#include <math.h>
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include "SlScenePSSMMaskTask_Platform.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/Common/SlMaterial2.h"
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlSceneAllocator.h"
#include "SlModel/Common/SlCamera.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderTarget.h"
#include <new>
#include "SlSceneTask.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlRender/Common/SlPrimitiveType.h"

class SlSceneManager;

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;

	const unsigned int kSteps = 11;
	const float kTenthPi = 0.31415927f;

	typedef SlResPtr<SlMaterial2> MaterialPtr;
}

SlPrimitive* g_SlScenePSSMMaskTask_HemiSphereShared;               // 0x00BC6AA0

float g_SlScenePSSMMaskTask_ForwardDepthBias;                                // 0x00BC6AA4

// The mask material's constants (the target and shadow texture mappings, the filter taps, the
// softness, the depth reconstruction) and per split the matrix from the camera's view space
// into its band of the shadow texture and the filter's texel scale.
void SlScenePSSMMaskTask::SetupShadowConstantsAndMatrices(SlRenderContext& context, const TexturePtr& target, SlSimdMath::SlMatrix4* matrices, SlSimdMath::SlVector4* scales)
{
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const SlCamera* const camera = m_sceneCamera->m_pCamera.Get();
	const float cameraNear = camera->m_near;
	const float cameraFar = camera->m_far;
	const float range = cameraFar - cameraNear;
	const float depthScale = cameraFar / range;
	const float depthOffset = (-cameraNear * cameraFar) / range;
	const unsigned int splits = shadowTask->m_cascadeCount;
	const float rows = static_cast<float>(shadowTask->m_maxCascades);
	const TexturePtr& shadow = SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture;
	const float texelX = 1.0f / static_cast<float>(shadow->m_width);
	const float texelY = 1.0f / static_cast<float>(shadow->m_height);
	const float splitStep = 1.0f / static_cast<float>(splits);
	SlMaterial2* const material = m_shadowsMaterial.Get();
	float* constants = 0;
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[0];
		if (buffer != 0)
		{
			buffer->m_locked = 1;
			constants = buffer->m_platform.Lock(context);
		}
	}
	constants[0x1C] = 0.5f;
	constants[0x1D] = -0.5f;
	constants[0x1E] = 0.5f / static_cast<float>(target->m_width) + 0.5f;
	constants[0x1F] = 0.5f / static_cast<float>(target->m_height) + 0.5f;
	constants[0x20] = static_cast<float>((SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture)->m_width) / static_cast<float>(m_rotations->m_width);
	constants[0x21] = (static_cast<float>((SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture)->m_height) / rows) / static_cast<float>(m_rotations->m_height);
	constants[0x22] = 0.0f;
	constants[0x23] = 0.0f;
	constants[0x24] = 0.0f;
	constants[0x25] = 0.0f;
	// the filter taps
	constants[0x26] = 0.527837f;
	constants[0x27] = -0.085868f;
	constants[0x28] = -0.040088f;
	constants[0x29] = 0.536087f;
	constants[0x2A] = -0.670445f;
	constants[0x2B] = -0.179949f;
	constants[0x2C] = -0.419418f;
	constants[0x2D] = -0.616039f;
	constants[0x2E] = 0.440453f;
	constants[0x2F] = -0.639399f;
	constants[0x30] = -0.757088f;
	constants[0x31] = 0.349334f;
	constants[0x32] = 0.574619f;
	constants[0x33] = 0.685879f;
	const float extent = shadowTask->m_extent * 2.0f;
	constants[0x34] = m_softNear / extent;
	constants[0x35] = m_softFar / extent;
	constants[0x36] = m_softness;
	if (SlRenderer_IsDeferredShading() == 0)
	{
		constants[0x35] -= g_SlScenePSSMMaskTask_ForwardDepthBias;
	}
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[0];
		if (buffer != 0)
		{
			buffer->m_locked = 0;
		}
	}
	float* depth = 0;
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		if (buffer != 0)
		{
			buffer->m_locked = 1;
			depth = buffer->m_platform.Lock(context);
		}
	}
	depth[0] = depthScale;
	depth[1] = depthOffset;
	depth[0x28] = static_cast<float>(shadow->m_width);
	depth[0x29] = static_cast<float>(shadow->m_height);
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		if (buffer != 0)
		{
			buffer->m_locked = 0;
		}
	}
	for (unsigned int i = 0; i < splits; ++i)
	{
		SlSimdMath::SlMatrixStack::PushUnitMatrix();
		const float band = static_cast<float>(i);
		const SlSimdMath::SlVector4 offset(SlSimdMath::SlVec(0.5f / static_cast<float>(shadow->m_width) + 0.5f,
			0.5f / static_cast<float>(shadow->m_height) + (band + 0.5f) / rows, 0.0f, 0.0f));
		SlSimdMath::SlMatrixStack::TranslateV(offset);
		SlSimdMath::SlMatrixStack::Scale(0.5f, -0.5f / rows, 1.0f);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_shadowTask.Get()->m_splitProjections[i]);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_shadowTask.Get()->m_splitViews[i]);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_sceneCamera->m_worldMatrix);
		SlSimdMath::SlMatrixStack::GetMatrix(&matrices[i]);
		SlSimdMath::SlMatrixStack::PopMatrix();
		const float blur = (1.0f - band * splitStep) * m_filterScale[i];
		SlSimdMath::SlVector4& scale = scales[i];
		scale[0] = blur * texelX;
		scale[1] = texelY * blur;
		scale[3] = texelY * blur;
		scale[2] = blur * texelX;
	}
}

// a scene task named "ShadowMaskTask" with nothing made yet; the blur and softness defaults
SlScenePSSMMaskTask::SlScenePSSMMaskTask()
{
	m_fade = 0.8f;
	m_mode = 0;
	m_pSelf = this;
	m_name = "ShadowMaskTask";
	m_filterScale[0] = 2.0f;
	m_filterScale[1] = 2.0f;
	m_filterScale[2] = 4.0f;
	m_filterScale[3] = 8.0f;
	m_softNear = 0.01f;
	m_softFar = 0.1f;
	m_softness = 1.0f;
}

int SlScenePSSMMaskTask::Id() const  // 0x00645010
{
	return ClassId();
}

int SlScenePSSMMaskTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlScenePSSMMaskTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// everything the task holds dropped when the last reference goes
void SlScenePSSMMaskTask::OnRefCount0()
{
	m_shadowTask.Reset();
	m_downscaleMaterial.Reset();
	m_shadowsMaterial.Reset();
	m_depth.Reset();
	m_rotations.Reset();
	m_hemiSphere.Reset();
	m_screenQuad.Reset();
	m_halfColour.Reset();
	m_quarter.Reset();
}

// The shadow mask, split by split: each split's sphere is marked in the stencil (its faded
// edge, and the previous split's sphere taken away), then the mask is drawn where marked with
// that split's shadow matrix; between splits the faded band is drawn again blending both
// splits, and after the last split the band fades out.
void SlScenePSSMMaskTask::RenderSplits(SlRenderContext& context)
{
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlSimdMath::SlMatrix4 matrices[4];
	SlSimdMath::SlVector4 scales[4];
	SetupShadowConstantsAndMatrices(context, m_depth, matrices, scales);
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const unsigned int splits = shadowTask->m_cascadeCount;
	const float fade = m_fade;
	// (the two states start as the stack leaves them; only the bits under their masks are used)
	SlRenderState stencil;
	SlRenderState mask;
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4 sphere = shadowTask->m_viewSpheres[i];
		const unsigned int first = i == 0;
		const float radius = sphere[3];
		const float fadedDepth = (1.0f - fade) * radius + sphere[2];
		{
			SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
			const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), fadedDepth, 1.0f);
			SlSimdMath::SlMatrixStack::TranslateV(centre);
			const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
			SlSimdMath::SlMatrixStack::ScaleV(radius);
			SlSimdMath::SlMatrix4 world;
			SlSimdMath::SlMatrixStack::GetMatrix(&world);
			SlSimdMath::SlMatrixStack::PopMatrix();
			SlModelLibrary::SetWorldMatrix(context, world);
			float* constants = 0;
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
				if (buffer != 0)
				{
					buffer->m_locked = 1;
					constants = buffer->m_platform.Lock(context);
				}
			}
			SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
			SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
		}
		{
			stencil.m_bits.m_depthEnable = 1;
			stencil.m_bits2.m_depthEnable = 0;
			stencil.m_bits.m_depthWriteEnable = 0;
			stencil.m_bits2.m_depthWriteEnable = 0;
			stencil.m_bits.m_cullEnable = 1;
			stencil.m_bits2.m_cullEnable = 0;
			stencil.m_bits.m_colourWriteMask = 0;
			stencil.m_bits2.m_colourWriteMask = 0;
			stencil.m_bits.m_stencilEnable = 1;
			stencil.m_bits2.m_stencilEnable = 0;
			stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
			stencil.m_bits2.m_stencilFunc = 0;
			stencil.m_bits.m_stencilRef = 1;
			stencil.m_bits2.m_stencilRef = 0;
			stencil.m_bits.m_stencilWriteMask = 0xFF;
			stencil.m_bits2.m_stencilWriteMask = 0;
			stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
			stencil.m_bits2.m_stencilDepthFail = 0;
			stencil.m_masks[0] = 0x2C000000;
			stencil.m_masks[3] = 7;
			stencil.m_masks[1] = 0x3C000;
			stencil.m_masks[2] = 0x0FFFFE01;
			SlRenderStateManager::PushState(context, stencil, 1);
			SlMaterial2* const material = m_shadowsMaterial.Get();
			material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
		if (i != 0)
		{
			const SlSimdMath::SlVector4& previous = shadowTask->m_viewSpheres[i - 1];
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(previous.X(), previous.Y(), previous[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(previous.W(), previous.W(), previous.W(), previous.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = 0x2C000000;
				stencil.m_masks[3] = 7;
				stencil.m_masks[1] = 0x3C000;
				stencil.m_masks[2] = 0x0FFFFE01;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
		}
		const bool useDepth118 = m_altDepth.Get() != 0;
		const void* const shadowTexture = &(SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture);
		mask.m_bits.m_depthEnable = 0;
		mask.m_bits2.m_depthEnable = 0;
		mask.m_bits.m_depthWriteEnable = 0;
		mask.m_bits2.m_depthWriteEnable = 0;
		mask.m_bits.m_cullEnable = 1;
		mask.m_bits2.m_cullEnable = 0;
		mask.m_bits.m_stencilEnable = 1;
		mask.m_bits2.m_stencilEnable = 0;
		mask.m_bits.m_stencilRef = 1;
		mask.m_bits2.m_stencilRef = 0;
		mask.m_bits.m_stencilWriteMask = 0;
		mask.m_bits2.m_stencilWriteMask = 0;
		mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
		mask.m_bits2.m_stencilFunc = 0;
		mask.m_masks[1] = 0;
		mask.m_masks[3] = 0;
		mask.m_masks[0] = 0x2C000000;
		mask.m_masks[2] = 0x0FFFFE01;
		SlRenderStateManager::PushState(context, mask, 1);
		float* constants = 0;
		{
			SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
			if (buffer != 0)
			{
				buffer->m_locked = 1;
				constants = buffer->m_platform.Lock(context);
			}
		}
		constants[4] = scales[i][0];
		constants[5] = scales[i][1];
		constants[6] = scales[i][2];
		constants[7] = scales[i][3];
		SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
		{
			SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
			if (buffer != 0)
			{
				buffer->m_locked = 0;
			}
		}
		{
			SlMaterial2* const material = m_shadowsMaterial.Get();
			SlSamplerState sampler;
			sampler.SetMinFilter(1);
			sampler.SetMagFilter(1);
			sampler.SetMipFilter(1);
			sampler.SetAddressU(2);
			sampler.SetAddressV(2);
			material->SetSamplerState(context, 0, sampler);
			material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
			material->SetSamplerState(context, 2, sampler);
			material->SetTexture(context, 2, shadowTexture);
			sampler.SetMinFilter(SlTextureFilter_Point);
			sampler.SetMagFilter(SlTextureFilter_Point);
			sampler.SetAddressU(SlTextureAddress_Wrap);
			sampler.SetAddressV(SlTextureAddress_Wrap);
			material->SetSamplerState(context, 1, sampler);
			material->SetTexture(context, 1, &m_rotations);
		}
		SlMaterial2* const material = m_shadowsMaterial.Get();
		material->Set(context, useDepth118 ? first * 2 + 0x11 : first * 2 + 2, 0);
		m_hemiSphere->Draw(context);
		material->Unset(context);
		SlRenderStateManager::PopState(context, 1);
		// the faded band: the sphere marked, its faded part taken away, then the band drawn
		if (i < splits - 1)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 1;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = 0x2C000000;
				stencil.m_masks[3] = 7;
				stencil.m_masks[1] = 0x3C000;
				stencil.m_masks[2] = 0x0FFFFE01;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), fadedDepth, 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = 0x2C000000;
				stencil.m_masks[3] = 7;
				stencil.m_masks[1] = 0x3C000;
				stencil.m_masks[2] = 0x0FFFFE01;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			mask.m_bits.m_depthEnable = 0;
			mask.m_bits2.m_depthEnable = 0;
			mask.m_bits.m_depthWriteEnable = 0;
			mask.m_bits2.m_depthWriteEnable = 0;
			mask.m_bits.m_cullEnable = 1;
			mask.m_bits2.m_cullEnable = 0;
			mask.m_bits.m_stencilEnable = 1;
			mask.m_bits2.m_stencilEnable = 0;
			mask.m_bits.m_stencilRef = 1;
			mask.m_bits2.m_stencilRef = 0;
			mask.m_bits.m_stencilWriteMask = 0;
			mask.m_bits2.m_stencilWriteMask = 0;
			mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
			mask.m_bits2.m_stencilFunc = 0;
			mask.m_masks[1] = 0;
			mask.m_masks[3] = 0;
			mask.m_masks[0] = 0x2C000000;
			mask.m_masks[2] = 0x0FFFFE01;
			SlRenderStateManager::PushState(context, mask, 1);
			constants = 0;
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 1;
					constants = buffer->m_platform.Lock(context);
				}
			}
			constants[2] = radius;
			constants[3] = radius - fade * radius;
			constants[4] = scales[i][0];
			constants[5] = scales[i][1];
			constants[6] = scales[i][2];
			constants[7] = scales[i][3];
			SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
			memcpy(constants + 0x14, &scales[i + 1], sizeof(float) * 4);
			SlMatrix4_StoreTransposed3x4(constants + 0x18, matrices[i + 1]);
			memcpy(constants + 0x24, &sphere, sizeof(float) * 4);
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
			{
				SlMaterial2* const material = m_shadowsMaterial.Get();
				SlSamplerState sampler;
				sampler.SetMinFilter(1);
				sampler.SetMagFilter(1);
				sampler.SetMipFilter(1);
				sampler.SetAddressU(2);
				sampler.SetAddressV(2);
				material->SetSamplerState(context, 0, sampler);
				material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
				material->SetSamplerState(context, 2, sampler);
				material->SetTexture(context, 2, shadowTexture);
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Wrap);
				sampler.SetAddressV(SlTextureAddress_Wrap);
				material->SetSamplerState(context, 1, sampler);
				material->SetTexture(context, 1, &m_rotations);
			}
			material->Set(context, useDepth118 ? first + 0x14 : first + 5, 0);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
		else
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 1;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = 0x2C000000;
				stencil.m_masks[3] = 7;
				stencil.m_masks[1] = 0x3C000;
				stencil.m_masks[2] = 0x0FFFFE01;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), fadedDepth, 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			{
				stencil.m_bits.m_depthEnable = 1;
				stencil.m_bits2.m_depthEnable = 0;
				stencil.m_bits.m_depthWriteEnable = 0;
				stencil.m_bits2.m_depthWriteEnable = 0;
				stencil.m_bits.m_cullEnable = 1;
				stencil.m_bits2.m_cullEnable = 0;
				stencil.m_bits.m_colourWriteMask = 0;
				stencil.m_bits2.m_colourWriteMask = 0;
				stencil.m_bits.m_stencilEnable = 1;
				stencil.m_bits2.m_stencilEnable = 0;
				stencil.m_bits.m_stencilFunc = SlCompareFunc_Always;
				stencil.m_bits2.m_stencilFunc = 0;
				stencil.m_bits.m_stencilRef = 0;
				stencil.m_bits2.m_stencilRef = 0;
				stencil.m_bits.m_stencilWriteMask = 0xFF;
				stencil.m_bits2.m_stencilWriteMask = 0;
				stencil.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
				stencil.m_bits2.m_stencilDepthFail = 0;
				stencil.m_masks[0] = 0x2C000000;
				stencil.m_masks[3] = 7;
				stencil.m_masks[1] = 0x3C000;
				stencil.m_masks[2] = 0x0FFFFE01;
				SlRenderStateManager::PushState(context, stencil, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, m_altDepth.Get() != 0 ? 0x1B : 0xC, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			mask.m_bits.m_depthEnable = 0;
			mask.m_bits2.m_depthEnable = 0;
			mask.m_bits.m_depthWriteEnable = 0;
			mask.m_bits2.m_depthWriteEnable = 0;
			mask.m_bits.m_cullEnable = 1;
			mask.m_bits2.m_cullEnable = 0;
			mask.m_bits.m_stencilEnable = 1;
			mask.m_bits2.m_stencilEnable = 0;
			mask.m_bits.m_stencilRef = 1;
			mask.m_bits2.m_stencilRef = 0;
			mask.m_bits.m_stencilWriteMask = 0;
			mask.m_bits2.m_stencilWriteMask = 0;
			mask.m_bits.m_stencilFunc = SlCompareFunc_Equal;
			mask.m_bits2.m_stencilFunc = 0;
			mask.m_masks[1] = 0;
			mask.m_masks[3] = 0;
			mask.m_masks[0] = 0x2C000000;
			mask.m_masks[2] = 0x0FFFFE01;
			SlRenderStateManager::PushState(context, mask, 1);
			constants = 0;
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 1;
					constants = buffer->m_platform.Lock(context);
				}
			}
			constants[2] = radius;
			constants[3] = radius - fade * radius;
			constants[4] = scales[i][0];
			constants[5] = scales[i][1];
			constants[6] = scales[i][2];
			constants[7] = scales[i][3];
			SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
			memcpy(constants + 0x24, &sphere, sizeof(float) * 4);
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
			{
				SlMaterial2* const material = m_shadowsMaterial.Get();
				SlSamplerState sampler;
				sampler.SetMinFilter(1);
				sampler.SetMagFilter(1);
				sampler.SetMipFilter(1);
				sampler.SetAddressU(2);
				sampler.SetAddressV(2);
				material->SetSamplerState(context, 0, sampler);
				material->SetTexture(context, 0, m_altDepth.Get() != 0 ? &m_altDepth : &m_depth);
				material->SetSamplerState(context, 2, sampler);
				material->SetTexture(context, 2, shadowTexture);
				sampler.SetMinFilter(SlTextureFilter_Point);
				sampler.SetMagFilter(SlTextureFilter_Point);
				sampler.SetAddressU(SlTextureAddress_Wrap);
				sampler.SetAddressV(SlTextureAddress_Wrap);
				material->SetSamplerState(context, 1, sampler);
				material->SetTexture(context, 1, &m_rotations);
			}
			unsigned int pass;
			const bool worldSphere = shadowTask->m_useWorldSphere[i] != 0;
			if (!useDepth118)
			{
				pass = worldSphere ? first * 2 + 2 : first * 2 + 9;
			}
			else
			{
				pass = worldSphere ? first * 2 + 0x11 : first * 2 + 0x18;
			}
			material->Set(context, pass, 0);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
	}
	SlRenderer::PopViewport(context);
}

// the hemisphere primitive dropped (the shared one forgotten when this was its last reference)
void SlScenePSSMMaskTask::ReleaseHemiSphere()
{
	SlPrimitive* const hemisphere = m_hemiSphere.Get();
	if (hemisphere != 0 && InterlockedExchangeAdd(&hemisphere->m_refCount, 0) == 1)
	{
		g_SlScenePSSMMaskTask_HemiSphereShared = 0;
	}
	m_hemiSphere.Reset();
}

SlScenePSSMMaskTask::~SlScenePSSMMaskTask()
{
	ReleaseHemiSphere();
}

void SlScenePSSMMaskTask::ReleaseRenderTargetsForResize()
{
	m_quarter = TexturePtr();
	m_altDepth = m_quarter;
	m_halfColour = m_altDepth;
	m_halfDepth = m_halfColour;
	m_depth = m_halfDepth;
	m_renderTarget.m_colour[0].m_texture = TexturePtr();
	m_renderTarget.m_depth = TexturePtr();
}

void SlScenePSSMMaskTask::SetTargets(SlRenderContext& context, const TexturePtr& target, const TexturePtr& depth, const TexturePtr& third)
{
	bool resized = false;
	if (m_depth.Get() != 0)
	{
		resized = m_depth->m_width != depth->m_width || m_depth->m_height != depth->m_height;
	}
	if (m_halfDepth.Get() == 0 || resized)
	{
		// (both branches are written out in full)
		if (SlRenderer_IsDeferredShading() != 0)
		{
			{
				const TexturePtr half = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_INTZ, 1, 0);
				m_halfDepth = half;
			}
			const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
			m_halfColour = halfB;
		}
		else
		{
			{
				const TexturePtr half = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_D24S8, 1, 0);
				m_halfDepth = half;
			}
			const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
			m_halfColour = halfB;
		}
		const TexturePtr quarter = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 2, depth->m_height >> 2, SlTextureFormat_A8R8G8B8, 1, 0);
		m_quarter = quarter;
	}
	m_depth = depth;
	m_altDepth = third;
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
}

void SlScenePSSMMaskTask_Platform::Init(SlRenderContext& context)
{
	if (g_SlScenePSSMMaskTask_HemiSphereShared != 0)
	{
		m_hemiSphere = SlResPtr<SlPrimitive>(g_SlScenePSSMMaskTask_HemiSphereShared);
	}
	if (m_hemiSphere.Get() != 0)
	{
		return;
	}
	SlResPtr<SlVertexDeclaration> declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = declaration.Get()->SetNumElements(context, 1);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);  // the position: three floats
	declaration.Get()->Create(context);
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = kSteps * kSteps;
	vertexParams.stride = declaration.Get()->GetStreamStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream.Get()->Create(context, &vertexParams);
	SlVertexStreamLockResult vertexLock = { vertexStream.Get()->m_stride, 0 };
	vertexStream.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = (kSteps - 1) * kSteps * 6;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream.Get()->Create(context, &indexParams);
	SlIndexStreamLockResult indexLock = { indexStream.Get()->m_indexSize, 0 };
	indexStream.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	float* vertex = static_cast<float*>(vertexLock.data);
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	unsigned short corner = 0;
	for (unsigned int ring = 0; ring <= kSteps - 1; ++ring)
	{
		const float latitude = static_cast<float>(ring) * kTenthPi;
		const float radius = sinf(latitude);
		const float height = cosf(latitude);
		for (unsigned int step = 0; step <= kSteps - 1; ++step)
		{
			const float longitude = static_cast<float>(step) * kTenthPi;
			const float x = cosf(longitude) * radius;
			const float z = sinf(longitude) * -radius;
			vertex += 3;
			vertex[-3] = x;
			vertex[-2] = height;
			vertex[-1] = z;
			if (ring != kSteps - 1)
			{
				const unsigned short below = corner + kSteps;
				index[0] = below;
				index[1] = corner;
				index[2] = below - 1;
				index[3] = below;
				index[4] = below - 10;
				index[5] = corner;
				index += 6;
				++corner;
			}
		}
	}
	vertexStream.Get()->m_platform.Unlock(context);
	indexStream.Get()->m_platform.Unlock(context);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	m_hemiSphere = SlPrimitive_Create();
	m_hemiSphere.Get()->Create(context, &params);
	g_SlScenePSSMMaskTask_HemiSphereShared = m_hemiSphere.Get();
}

void SlScenePSSMMaskTask::SetupViewport(const TexturePtr& texture, SlViewport& viewport)
{
	viewport.m_x = 0;
	viewport.m_y = 0;
	const unsigned int width = texture.Get()->m_width;
	const unsigned int height = texture.Get()->m_height;
	viewport.m_width = width;
	viewport.m_height = height;
	viewport.m_minZ = 0.0f;
	viewport.m_maxZ = 1.0f;
	viewport.m_scissorX = 0;
	viewport.m_scissorY = 0;
	viewport.m_scissorWidth = width;
	viewport.m_scissorHeight = height;
}

// Guessed: name. The split's shadow constants (buffer 1 of the shadow material): its scale and its matrix (with
// twoSplits the next split's as well) and, with fadeSphere, the sphere's fade depths and the sphere itself.
static inline void RenderSplits2_SetShadowConstants(SlRenderContext& context, SlMaterial2* material,
	const SlSimdMath::SlVector4& sphere, float fade, const SlSimdMath::SlVector4* scales,
	const SlSimdMath::SlMatrix4* matrices, unsigned int i, bool fadeSphere, bool twoSplits)
{
	float* constants = 0;
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		if (buffer != 0)
		{
			buffer->m_locked = 1;
			constants = buffer->m_platform.Lock(context);
		}
	}
	if (fadeSphere)
	{
		constants[2] = sphere[3];
		constants[3] = sphere[3] - fade * sphere[3];
	}
	memcpy(constants + 4, &scales[i], sizeof(float) * 4);
	if (twoSplits)
	{
		memcpy(constants + 0x14, &scales[i + 1], sizeof(float) * 4);
	}
	SlMatrix4_StoreTransposed3x4(constants + 8, matrices[i]);
	if (twoSplits)
	{
		SlMatrix4_StoreTransposed3x4(constants + 0x18, matrices[i + 1]);
	}
	if (fadeSphere)
	{
		memcpy(constants + 0x24, &sphere, sizeof(float) * 4);
	}
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[1];
		if (buffer != 0)
		{
			buffer->m_locked = 0;
		}
	}
}

// The soft shadow mask: the depth is reduced to half size, the splits' masks are drawn there,
// blurred down to a quarter, and then composited at full size, where each split's edges and
// faded bands are drawn again at full resolution.
void SlScenePSSMMaskTask::RenderSplits2(SlRenderContext& context)
{
	const SlScenePSSMTask* const shadowTask = m_shadowTask.Get();
	const unsigned int splits = shadowTask->m_cascadeCount;
	const void* const shadowTexture = &(SlRenderer_IsDeferredShading() == 0 ? shadowTask->m_platform.m_colourTarget : shadowTask->m_shadowTexture);
	SlViewport viewport;
	SlSceneCamera* const view = m_sceneCamera.Get();
	SlModelLibrary::SetViewMatrix(context, view->m_viewMatrix);
	view->m_pCamera->Set(context);
	SlMaterial2* const mask = m_shadowsMaterial.Get();
	SlMaterial2* const filter = m_downscaleMaterial.Get();
	SlSamplerState pointSampler;
	pointSampler.SetAddressU(2);
	pointSampler.SetAddressV(2);
	pointSampler.SetMinFilter(1);
	pointSampler.SetMagFilter(1);
	SlSamplerState blurSampler;
	blurSampler.SetAddressU(2);
	blurSampler.SetAddressV(2);
	blurSampler.SetMinFilter(2);
	blurSampler.SetMagFilter(2);
	SlSamplerState softSampler;
	softSampler.SetAddressU(0);
	softSampler.SetAddressV(0);
	softSampler.SetMinFilter(1);
	softSampler.SetMagFilter(1);
	const bool useDepth118 = m_altDepth.Get() != 0;
	const void* const depthInput = useDepth118 ? &m_altDepth : &m_depth;
	mask->SetSamplerState(context, 3, blurSampler);
	mask->SetTexture(context, 3, &m_quarter);
	mask->SetSamplerState(context, 0, pointSampler);
	mask->SetTexture(context, 0, depthInput);
	mask->SetTexture(context, 2, shadowTexture);
	mask->SetSamplerState(context, 2, pointSampler);
	mask->SetSamplerState(context, 1, softSampler);
	mask->SetTexture(context, 1, &m_rotations);
	// the depth reduced to half size: the farthest of each 2x2 block
	SlRenderState state;
	{
		SlRenderTarget target;
		target.m_depth = m_halfDepth;
		target.m_colour[0].m_texture = m_halfColour;
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		SlRenderer_Platform::ClearRenderTarget(context, m_clear);
		SetupViewport(m_halfDepth, viewport);
		SlRenderer::PushViewport(context, viewport);
	}
	{
		const float texelX = 1.0f / static_cast<float>(m_depth->m_width);
		const float texelY = 1.0f / static_cast<float>(m_depth->m_height);
		{
			float x0 = texelX * 0.5f;
			float y0 = texelY * 0.5f;
			float x1 = texelX * 1.5f;
			float y1 = texelY * 1.5f;
			SlConstantBuffer* const buffer = m_downscaleMaterial->m_pConstantBuffers[0];
			float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
			constants[0] = x0;
			constants[1] = y0;
			constants[4] = x1;
			constants[5] = y0;
			constants[8] = x0;
			constants[9] = y1;
			constants[0xC] = x1;
			constants[0xD] = y1;
			if (buffer != 0)
			{
				buffer->m_locked = 0;
			}
		}
	}
	state.m_bits.m_depthFunc = SlCompareFunc_Always;
	state.m_bits2.m_depthFunc = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 1;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Replace;
	state.m_bits2.m_stencilPass = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilRef = 1;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilFail = 0;
	state.m_masks[0] = 0x3C000000;
	state.m_masks[1] = 0x3F800;
	state.m_masks[3] = 0x3F;
	state.m_masks[2] = 0x7FFFFE01;
	SlRenderStateManager::PushState(context, state, 0);
	filter->SetSamplerState(context, 0, pointSampler);
	filter->SetTexture(context, 0, depthInput);
	{
		unsigned int pass = useDepth118 ? 6 : 2;
		filter->Set(context, pass, 0);
		m_screenQuad->Draw(context);
		filter->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	// the splits' masks at half size, the shadow scales doubled to match
	SlRenderState outer;
	outer.m_bits2.m_depthFunc = 0;
	outer.m_bits.m_depthFunc = SlCompareFunc_Greater;
	outer.m_masks[1] = 0x3800;
	SlRenderStateManager::PushState(context, outer, 1);
	SlSimdMath::SlMatrix4 halfMatrices[4];
	SlSimdMath::SlVector4 halfScales[4];
	SetupShadowConstantsAndMatrices(context, m_halfDepth, halfMatrices, halfScales);
	const SlSimdMath::SlVec two(2.0f, 2.0f, 2.0f, 2.0f);
	for (int i = 0; i < 4; ++i)
	{
		(SlSimdMath::SlVec(halfScales[i]) * two).Store(halfScales[i]);
	}
	SlRenderState firstSplit;
	SlRenderState laterSplit;
	SlRenderState edge;
	firstSplit.m_bits2.m_stencilDepthFail = 0;
	firstSplit.m_bits2.m_stencilPass = 0;
	firstSplit.m_bits.m_depthEnable = 1;
	firstSplit.m_bits2.m_depthEnable = 0;
	firstSplit.m_bits.m_depthWriteEnable = 0;
	firstSplit.m_bits2.m_depthWriteEnable = 0;
	firstSplit.m_bits.m_cullEnable = 1;
	firstSplit.m_bits2.m_cullEnable = 0;
	firstSplit.m_bits.m_stencilEnable = 1;
	firstSplit.m_bits2.m_stencilEnable = 0;
	firstSplit.m_bits.m_stencilRef = 0;
	firstSplit.m_bits2.m_stencilRef = 0;
	firstSplit.m_bits.m_stencilWriteMask = 0xFF;
	firstSplit.m_bits2.m_stencilWriteMask = 0;
	firstSplit.m_bits.m_stencilFunc = SlCompareFunc_Always;
	firstSplit.m_bits2.m_stencilFunc = 0;
	firstSplit.m_bits.m_stencilFail = SlStencilOp_Keep;
	firstSplit.m_bits2.m_stencilFail = 0;
	firstSplit.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	firstSplit.m_bits.m_stencilPass = SlStencilOp_Replace;
	firstSplit.m_masks[0] = 0x2C000000;
	firstSplit.m_masks[3] = 0x3F;
	firstSplit.m_masks[2] = 0x7FFFFE01;
	laterSplit.m_bits.m_depthEnable = 1;
	laterSplit.m_bits2.m_depthEnable = 0;
	laterSplit.m_bits.m_depthWriteEnable = 0;
	laterSplit.m_bits2.m_depthWriteEnable = 0;
	laterSplit.m_bits.m_cullEnable = 1;
	laterSplit.m_bits2.m_cullEnable = 0;
	laterSplit.m_bits.m_stencilEnable = 1;
	laterSplit.m_bits2.m_stencilEnable = 0;
	laterSplit.m_bits.m_stencilRef = 1;
	laterSplit.m_bits2.m_stencilRef = 0;
	laterSplit.m_bits.m_stencilWriteMask = 0;
	laterSplit.m_bits2.m_stencilWriteMask = 0;
	laterSplit.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	laterSplit.m_bits2.m_stencilFunc = 0;
	laterSplit.m_bits.m_stencilFail = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilFail = 0;
	laterSplit.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilDepthFail = 0;
	laterSplit.m_bits.m_stencilPass = SlStencilOp_Keep;
	laterSplit.m_bits2.m_stencilPass = 0;
	laterSplit.m_masks[0] = 0x2C000000;
	laterSplit.m_masks[3] = 0x3F;
	laterSplit.m_masks[2] = 0x7FFFFE01;
	edge.m_bits.m_colourWriteMask = 0;
	edge.m_bits2.m_colourWriteMask = 0;
	edge.m_bits.m_depthEnable = 1;
	edge.m_bits2.m_depthEnable = 0;
	edge.m_bits.m_depthWriteEnable = 0;
	edge.m_bits2.m_depthWriteEnable = 0;
	edge.m_bits.m_cullEnable = 1;
	edge.m_bits2.m_cullEnable = 0;
	edge.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	edge.m_bits2.m_stencilDepthFail = 0;
	edge.m_bits.m_stencilPass = SlStencilOp_Replace;
	edge.m_bits2.m_stencilPass = 0;
	edge.m_bits.m_stencilEnable = 1;
	edge.m_bits2.m_stencilEnable = 0;
	edge.m_bits.m_stencilRef = 0;
	edge.m_bits2.m_stencilRef = 0;
	edge.m_bits.m_stencilWriteMask = 0xFF;
	edge.m_bits2.m_stencilWriteMask = 0;
	edge.m_bits.m_stencilFunc = SlCompareFunc_Always;
	edge.m_bits2.m_stencilFunc = 0;
	edge.m_bits.m_stencilFail = SlStencilOp_Keep;
	edge.m_bits2.m_stencilFail = 0;
	edge.m_masks[0] = 0x2C000000;
	edge.m_masks[3] = 0x3F;
	edge.m_masks[1] = 0x3C000;
	edge.m_masks[2] = 0x7FFFFE01;
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4& sphere = shadowTask->m_viewSpheres[i];
		const bool last = i == splits - 1;
		{
			float depth = last ? sphere[2] : (1.0f - m_fade) * sphere[3] + sphere[2];
			SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
			const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), depth, 1.0f);
			SlSimdMath::SlMatrixStack::TranslateV(centre);
			const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
			SlSimdMath::SlMatrixStack::ScaleV(radius);
			SlSimdMath::SlMatrix4 world;
			SlSimdMath::SlMatrixStack::GetMatrix(&world);
			SlSimdMath::SlMatrixStack::PopMatrix();
			SlModelLibrary::SetWorldMatrix(context, world);
			float* constants = 0;
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
				if (buffer != 0)
				{
					buffer->m_locked = 1;
					constants = buffer->m_platform.Lock(context);
				}
			}
			SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
			SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
		}
		SlRenderStateManager::PushState(context, (i == 0 ? firstSplit : laterSplit), 0);
		float* constants = 0;
		{
			SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
			if (buffer != 0)
			{
				buffer->m_locked = 1;
				constants = buffer->m_platform.Lock(context);
			}
		}
		constants[4] = halfScales[i][0];
		constants[5] = halfScales[i][1];
		constants[6] = halfScales[i][2];
		constants[7] = halfScales[i][3];
		SlMatrix4_StoreTransposed3x4(constants + 8, halfMatrices[i]);
		if (last)
		{
			constants[2] = sphere[3];
			constants[3] = sphere[3] - m_fade * sphere[3];
			constants[0x24] = sphere[0];
			constants[0x25] = sphere[1];
			constants[0x26] = sphere[2];
			constants[0x27] = sphere[3];
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
			mask->Set(context, useDepth118 ? 0x19 : 10, 0);
		}
		else
		{
			{
				SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[1];
				if (buffer != 0)
				{
					buffer->m_locked = 0;
				}
			}
			mask->Set(context, useDepth118 ? 0x12 : 3, 0);
		}
		m_hemiSphere->Draw(context);
		mask->Unset(context);
		SlRenderStateManager::PopState(context, 1);
		if (i != 0 && !last)
		{
			{
				unsigned int pass = useDepth118 ? 0x1B : 0xC;
				SlRenderStateManager::PushState(context, edge, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
	}
	SlRenderer::PopViewport(context);
	// blurred down to a quarter
	{
		SlRenderTarget target;
		target.m_colour[0].m_texture = m_quarter;
		SlRenderer::SetRenderTarget(context, target, 0, 0);
		const TexturePtr& size = m_quarter;
		const unsigned int width = size->m_width;
		const unsigned int height = size->m_height;
		viewport.m_scissorWidth = width;
		viewport.m_width = width;
		viewport.m_height = height;
		viewport.m_scissorHeight = height;
		SlRenderer::PushViewport(context, viewport);
	}
	{
		const float texelX = 1.0f / static_cast<float>(m_halfColour->m_width);
		const float texelY = 1.0f / static_cast<float>(m_halfColour->m_height);
		{
			float x0 = texelX * -1.0f;
			float y0 = texelY * -1.0f;
			SlConstantBuffer* const buffer = m_downscaleMaterial->m_pConstantBuffers[0];
			float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
			constants[0] = x0;
			constants[1] = y0;
			constants[4] = texelX;
			constants[5] = y0;
			constants[8] = x0;
			constants[9] = texelY;
			constants[0xC] = texelX;
			constants[0xD] = texelY;
			if (buffer != 0)
			{
				buffer->m_locked = 0;
			}
		}
	}
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[1] = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	state.m_masks[0] = 0x3C000000;
	SlRenderStateManager::PushState(context, state, 0);
	filter->SetSamplerState(context, 0, pointSampler);
	filter->SetTexture(context, 0, &m_halfColour);
	{
		unsigned int pass = useDepth118 ? 7 : 3;
		filter->Set(context, pass, 0);
		m_screenQuad->Draw(context);
		filter->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
	// composited at full size
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_alphaTestEnable = 1;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_bits.m_alphaRef = 0xFF;
	state.m_bits2.m_alphaRef = 0;
	state.m_bits.m_alphaFunc = SlCompareFunc_Equal;
	state.m_bits2.m_alphaFunc = 0;
	state.m_bits.m_stencilEnable = 1;
	state.m_bits2.m_stencilEnable = 0;
	state.m_bits.m_stencilRef = 0;
	state.m_bits2.m_stencilRef = 0;
	state.m_bits.m_stencilWriteMask = 0xFF;
	state.m_bits2.m_stencilWriteMask = 0;
	state.m_bits.m_stencilFunc = SlCompareFunc_Always;
	state.m_bits2.m_stencilFunc = 0;
	state.m_bits.m_stencilFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilFail = 0;
	state.m_bits.m_stencilDepthFail = SlStencilOp_Replace;
	state.m_bits2.m_stencilDepthFail = 0;
	state.m_bits.m_stencilPass = SlStencilOp_Replace;
	state.m_bits2.m_stencilPass = 0;
	state.m_masks[1] = 0x7FF;
	state.m_masks[0] = 0x7C000000;
	state.m_masks[3] = 0x3F;
	state.m_masks[2] = 0x7FFFFE01;
	SlRenderStateManager::PushState(context, state, 0);
	{
		unsigned int pass = useDepth118 ? 0x1C : 0xD;
		mask->Set(context, pass, 0);
		m_screenQuad->Draw(context);
		mask->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
	// the splits' edges and bands at full resolution
	SlRenderState pass2;
	SlRenderState stencil2;
	SlRenderState pass3;
	pass2.m_bits.m_depthEnable = 1;
	pass2.m_bits2.m_depthEnable = 0;
	pass2.m_bits.m_depthWriteEnable = 0;
	pass2.m_bits2.m_depthWriteEnable = 0;
	pass2.m_bits.m_cullEnable = 1;
	pass2.m_bits2.m_cullEnable = 0;
	pass2.m_bits.m_stencilEnable = 1;
	pass2.m_bits2.m_stencilEnable = 0;
	pass2.m_bits.m_stencilRef = 1;
	pass2.m_bits2.m_stencilRef = 0;
	pass2.m_bits.m_stencilWriteMask = 0;
	pass2.m_bits2.m_stencilWriteMask = 0;
	pass2.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	pass2.m_bits2.m_stencilFunc = 0;
	pass2.m_masks[0] = 0x2C000000;
	pass2.m_masks[1] = 0;
	pass2.m_masks[3] = 0;
	pass2.m_masks[2] = 0x0FFFFE01;
	stencil2.m_bits2.m_stencilDepthFail = 0;
	stencil2.m_bits2.m_stencilPass = 0;
	stencil2.m_bits.m_colourWriteMask = 0;
	stencil2.m_bits2.m_colourWriteMask = 0;
	stencil2.m_bits.m_depthEnable = 1;
	stencil2.m_bits2.m_depthEnable = 0;
	stencil2.m_bits.m_depthWriteEnable = 0;
	stencil2.m_bits2.m_depthWriteEnable = 0;
	stencil2.m_bits.m_cullEnable = 1;
	stencil2.m_bits2.m_cullEnable = 0;
	stencil2.m_masks[0] = 0x2C000000;
	stencil2.m_bits.m_stencilDepthFail = SlStencilOp_Keep;
	stencil2.m_bits.m_stencilPass = SlStencilOp_Replace;
	stencil2.m_bits.m_stencilEnable = 1;
	stencil2.m_bits.m_stencilRef = 0;
	stencil2.m_bits.m_stencilWriteMask = 0xFF;
	stencil2.m_bits.m_stencilFunc = SlCompareFunc_NotEqual;
	stencil2.m_bits.m_stencilFail = SlStencilOp_Keep;
	stencil2.m_masks[3] = 0x3F;
	stencil2.m_masks[1] = 0x3C000;
	stencil2.m_masks[2] = 0x7FFFFE01;
	stencil2.m_bits2.m_stencilEnable = 0;
	stencil2.m_bits2.m_stencilRef = 0;
	stencil2.m_bits2.m_stencilWriteMask = 0;
	stencil2.m_bits2.m_stencilFunc = 0;
	stencil2.m_bits2.m_stencilFail = 0;
	pass3.m_bits.m_depthEnable = 0;
	pass3.m_bits2.m_depthEnable = 0;
	pass3.m_bits.m_depthWriteEnable = 0;
	pass3.m_bits2.m_depthWriteEnable = 0;
	pass3.m_bits.m_cullEnable = 1;
	pass3.m_bits2.m_cullEnable = 0;
	pass3.m_bits.m_stencilEnable = 1;
	pass3.m_bits2.m_stencilEnable = 0;
	pass3.m_bits.m_stencilRef = 1;
	pass3.m_bits2.m_stencilRef = 0;
	pass3.m_bits.m_stencilWriteMask = 0;
	pass3.m_bits2.m_stencilWriteMask = 0;
	pass3.m_bits.m_stencilFunc = SlCompareFunc_Equal;
	pass3.m_bits2.m_stencilFunc = 0;
	pass3.m_masks[0] = 0x2C000000;
	pass3.m_masks[1] = 0;
	pass3.m_masks[3] = 0;
	pass3.m_masks[2] = 0x0FFFFE01;
	SlSimdMath::SlMatrix4 matrices[4];
	SlSimdMath::SlVector4 scales[4];
	SetupShadowConstantsAndMatrices(context, m_depth, matrices, scales);
	for (unsigned int i = 0; i < splits; ++i)
	{
		const SlSimdMath::SlVector4& sphere = shadowTask->m_viewSpheres[i];
		const unsigned int first = i == 0;
		const float fadedDepth = (1.0f - m_fade) * sphere[3] + sphere[2];
		if (i == splits - 1)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, true, false);
			{
				unsigned int pass = useDepth118 ? first * 2 + 0x18 : first * 2 + 9;
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				unsigned int pass = useDepth118 ? 0x1B : 0xC;
				SlRenderStateManager::PushState(context, stencil2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			SlRenderStateManager::PushState(context, pass3, 1);
			{
				unsigned int pass = useDepth118 ? 0x1D : 0xE;
				mask->Set(context, pass, 0);
				m_screenQuad->Draw(context);
				mask->Unset(context);
			}
			SlRenderStateManager::PopState(context, 1);
			continue;
		}
		if (i < 2)
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), fadedDepth, 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, false, false);
			{
				unsigned int pass = useDepth118 ? first * 2 + 0x11 : first * 2 + 2;
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				unsigned int pass = useDepth118 ? 0x1B : 0xC;
				SlRenderStateManager::PushState(context, stencil2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, true, true);
			{
				unsigned int pass = useDepth118 ? first + 0x14 : first + 5;
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
		else
		{
			{
				SlSimdMath::SlMatrixStack::PushLoadMatrix(m_sceneCamera->m_worldMatrix);
				const SlSimdMath::SlVector4 centre = SlSimdMath::SlVec(sphere.X(), sphere.Y(), sphere[2], 1.0f);
				SlSimdMath::SlMatrixStack::TranslateV(centre);
				const SlSimdMath::SlVector4 radius = SlSimdMath::SlVec(sphere.W(), sphere.W(), sphere.W(), sphere.W());
				SlSimdMath::SlMatrixStack::ScaleV(radius);
				SlSimdMath::SlMatrix4 world;
				SlSimdMath::SlMatrixStack::GetMatrix(&world);
				SlSimdMath::SlMatrixStack::PopMatrix();
				SlModelLibrary::SetWorldMatrix(context, world);
				float* constants = 0;
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 1;
						constants = buffer->m_platform.Lock(context);
					}
				}
				SlSimdMath::Transpose(SlSimdMath::SlMat(context.m_worldViewProjection)).Store(constants);
				SlMatrix4_StoreTransposed3x4(constants + 0x10, context.m_worldView);
				{
					SlConstantBuffer* const buffer = m_shadowsMaterial->m_pConstantBuffers[0];
					if (buffer != 0)
					{
						buffer->m_locked = 0;
					}
				}
			}
			RenderSplits2_SetShadowConstants(context, m_shadowsMaterial.Get(), sphere, m_fade, scales, matrices, i, false, false);
			{
				unsigned int pass = useDepth118 ? 0x11 : 2;
				SlRenderStateManager::PushState(context, pass2, 1);
				SlMaterial2* const material = m_shadowsMaterial.Get();
				material->Set(context, pass, 0);
				m_hemiSphere->Draw(context);
				material->Unset(context);
				SlRenderStateManager::PopState(context, 1);
			}
		}
		{
			unsigned int pass = useDepth118 ? 0x1B : 0xC;
			SlRenderStateManager::PushState(context, stencil2, 1);
			SlMaterial2* const material = m_shadowsMaterial.Get();
			material->Set(context, pass, 0);
			m_hemiSphere->Draw(context);
			material->Unset(context);
			SlRenderStateManager::PopState(context, 1);
		}
	}
	SlRenderer::PopViewport(context);
	SlRenderStateManager::PopState(context, 1);
}

// the mask drawn between a scene's begin and end, the second way in mode 1
void SlScenePSSMMaskTask::Process(SlRenderContext& context, SlSceneManager*)
{
	SlDisplay::BeginScene(context, 0);
	if (m_mode == 1)
	{
		RenderSplits2(context);
	}
	else
	{
		RenderSplits(context);
	}
	SlDisplay::EndScene(context, 0);
}
// The task over a shadow task's splits: the depth and its alternative, the random rotation
// texture of the soft filter (32x32 half-float rotations from a xorshift sequence), the mask and
// depth-reduction materials, the full screen quad, the render state and clear, the viewport over
// the target, and the half and quarter size targets.
void SlScenePSSMMaskTask::Init(SlRenderContext& context, const SlSceneRef<SlScenePSSMTask>& shadowTask, const TexturePtr& target, const TexturePtr& depth,
	const TexturePtr& depth118)
{
	m_shadowTask = shadowTask;
	m_depth = depth;
	m_altDepth = depth118;
	// the rotation texture
	SlTextureCreationParams params;
	params.m_width = 0x20;
	params.m_height = 0x20;
	params.m_format = 0xD;
	m_rotations = SlTexture_Create();
	m_rotations.Get()->Create(context, params);
	m_shadowsMaterial = SlMaterial2_Allocate();
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("sceneshadows.material")>::Calc("sceneshadows.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		m_shadowsMaterial.Get()->Instance(context, found);
	}
	m_downscaleMaterial = SlMaterial2_Allocate();
	{
		const MaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<sizeof("downscaledepthbuffer.material")>::Calc("downscaledepthbuffer.material", kFnvOffsetBasis),
			SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		m_downscaleMaterial.Get()->Instance(context, found);
	}
	SlSamplerState sampler;
	sampler.SetMinFilter(1);
	sampler.SetMagFilter(1);
	sampler.SetMipFilter(1);
	sampler.SetAddressU(2);
	sampler.SetAddressV(2);
	m_downscaleMaterial.Get()->SetSamplerState(context, 0, sampler);
	m_screenQuad = CreateScreenQuad(context);
	m_renderState.m_masks[0] |= 0x3C000000;
	m_renderState.m_bits.m_depthEnable = 0;
	m_renderState.m_bits2.m_depthEnable = 0;
	m_renderState.m_bits.m_depthWriteEnable = 0;
	m_renderState.m_bits2.m_depthWriteEnable = 0;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_renderTarget.m_colour[0].m_texture = target;
	m_renderTarget.m_depth = depth;
	const unsigned int width = target->m_width;
	const unsigned int height = target->m_height;
	m_viewport.m_height = height;
	m_viewport.m_scissorHeight = height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = width;
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = width;
	m_clear.m_colour[2] = 1.0f;
	m_clear.m_colour[1] = 1.0f;
	m_clear.m_colour[0] = 1.0f;
	m_clear.m_colour[3] = 0.5f;
	m_clear.m_flags = kClear_ColourMask;
	m_renderTarget.m_depthFlags = 0x11;
	// each texel a random rotation (cos, sin, -sin, cos)
	SlTextureLock lock;
	m_rotations.Get()->m_platform.Lock(context, &lock, 0, 0, 2);
	SlQuickRand32 random;
	random.Seed(0x73DBC934);
	unsigned short* row = reinterpret_cast<unsigned short*>(lock.m_pBits);
	for (unsigned int y = 0; y < m_rotations.Get()->m_height; ++y)
	{
		unsigned short* texel = row;
		for (unsigned int x = 0; x < m_rotations.Get()->m_width; ++x)
		{
			const float angle = (random.genrand_f32() * 2.0f - 1.0f) * kPi;
			const float c = cosf(angle);
			const float s = sinf(angle);
			texel[0] = ::half(c).m_bits;
			texel[1] = ::half(s).m_bits;
			texel[2] = ::half(-s).m_bits;
			texel[3] = ::half(c).m_bits;
			texel += 4;
		}
		row += lock.m_pitch >> 1;
	}
	m_rotations.Get()->m_platform.Unlock(context, &lock, 0, 0);
	// the half size depth (format 8, or 10 for the deferred renderer) and colour, the quarter
	// size colour
	if (SlRenderer_IsDeferredShading() != 0)
	{
		{
			const TexturePtr half = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_INTZ, 1, 0);
			m_halfDepth = half;
		}
		const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
		m_halfColour = halfB;
	}
	else
	{
		{
			const TexturePtr half = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_D24S8, 1, 0);
			m_halfDepth = half;
		}
		const TexturePtr halfB = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 1, depth->m_height >> 1, SlTextureFormat_A8R8G8B8, 1, 0);
		m_halfColour = halfB;
	}
	{
		const TexturePtr quarter = SlSceneTaskHelper_Platform::CreateRenderTarget(context, depth->m_width >> 2, depth->m_height >> 2, SlTextureFormat_A8R8G8B8, 1, 0);
		m_quarter = quarter;
	}
	static_cast<SlScenePSSMMaskTask_Platform*>(this)->SlScenePSSMMaskTask_Platform::Init(context);
}
