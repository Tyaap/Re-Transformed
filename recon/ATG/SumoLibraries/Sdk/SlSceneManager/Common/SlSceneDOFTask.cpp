#include "SlMemory/Common/SlMemory.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneDOFTask.h"
#include "SlSceneManager/PcDx9/SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlResPtr.h"
#include "SlSamplerState.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlSceneTask.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneDeferredShadingTask.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <string.h>
#include <new>

class SlSceneManager;

namespace
{
	typedef SlResPtr<SlTexture> TexturePtr;

	typedef SlResPtr<SlMaterial2> DofMaterialPtr;
}

bool SlSceneDOFTask::ms_bEnabled;  // 0x00BC6A00
bool SlSceneDOFTask::ms_bFullResolution;  // 0x00BC6A01
bool SlSceneDOFTask::ms_bTrackPosition;  // 0x00BC6A02
float SlSceneDOFTask::ms_dofLerpScale[4];  // 0x00BC69F0
float SlSceneDOFTask::ms_dofLerpBias[4];  // 0x00BC69E0
float SlSceneDOFTask::ms_nearDistances[2];  // 0x00BC69D0
float SlSceneDOFTask::ms_farDistances[2];  // 0x00BC69C8
float SlSceneDOFTask::ms_nearStrength;  // 0x00BC69C4
float SlSceneDOFTask::ms_farStrength;  // 0x00BC69C0
SlSimdMath::SlVector4 SlSceneDOFTask::ms_positionToTrack;  // 0x00BC6A10

// a viewport over the whole texture
void SlSceneDOFTask::SetupViewport(const TexturePtr& texture, SlViewport& viewport)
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

// the 13 taps of a 5x5 diamond (|x| + |y| <= 2) with Gaussian weights (rho 1) scaled so that
// they sum to the multiplier
void SlSceneDOFTask::GetSampleOffsetsGaussBlur5x5(unsigned int width, unsigned int height, float* offsets, float* weights, float multiplier)
{
	const float tu = 1.0f / static_cast<float>(width);
	const float tv = 1.0f / static_cast<float>(height);
	float total = 0.0f;
	unsigned int index = 0;
	for (int x = -2; x <= 2; ++x)
	{
		for (int y = -2; y <= 2; ++y)
		{
			const float fx = static_cast<float>(x);
			const float fy = static_cast<float>(y);
			if (fabsf(fy) + fabsf(fx) > 2.0f)
			{
				continue;
			}
			offsets[index * 4] = fx * tu;
			offsets[index * 4 + 1] = fy * tv;
			offsets[index * 4 + 2] = 0.0f;
			offsets[index * 4 + 3] = 0.0f;
			const float weight = GaussianDistribution(fx, fy, 1.0f);
			weights[index * 4] = weight;
			weights[index * 4 + 1] = weight;
			weights[index * 4 + 2] = weight;
			weights[index * 4 + 3] = weight;
			total += weight;
			++index;
		}
	}
	for (unsigned int i = 0; i < index; ++i)
	{
		for (unsigned int c = 0; c < 4; ++c)
		{
			weights[i * 4 + c] *= multiplier / total;
		}
	}
}

void SlSceneDOFTask::SetDOFParams(bool enabled, float nearStart, float nearEnd, float farStart, float farEnd, float nearStrength, float farStrength,
	float lerpA, float lerpB, float lerpC, bool fullResolution, bool trackPosition, const SlSimdMath::SlVector4& position)
{
	ms_bEnabled = enabled;
	ms_bFullResolution = fullResolution;
	ms_bTrackPosition = trackPosition;
	ms_dofLerpScale[0] = -1.0f / lerpA;
	ms_dofLerpScale[1] = -1.0f / lerpB;
	ms_dofLerpScale[2] = -1.0f / lerpC;
	ms_dofLerpScale[3] = 1.0f / lerpC;
	ms_dofLerpBias[0] = 1.0f;
	ms_dofLerpBias[1] = (1.0f - lerpC) / lerpB;
	ms_dofLerpBias[2] = 1.0f / lerpC;
	ms_dofLerpBias[3] = (lerpC - 1.0f) / lerpC;
	ms_nearDistances[0] = nearStart;
	ms_nearDistances[1] = nearEnd;
	ms_farDistances[0] = farStart;
	ms_farDistances[1] = farEnd;
	ms_nearStrength = nearStrength;
	ms_farStrength = farStrength;
	ms_positionToTrack = position;
}

// the two dimensional normal distribution's density at (x, y)
float SlSceneDOFTask::GaussianDistribution(float x, float y, float rho)
{
	const float g = expf(-(x * x + y * y) / (rho * (rho + rho)));
	const float scale = 1.0f / sqrtf(static_cast<float>(kTwoPi * rho * rho));
	return scale * g;
}

void SlSceneDOFTask::SetShaderConstants(SlRenderContext& context)
{
	float* const constants = m_material->LockConstants(context, 0);
	float nearStart;
	float nearEnd;
	float farStart;
	float farEnd;
	if (ms_bTrackPosition)
	{
		const SlSimdMath::SlMatrix4& world = m_sceneCamera->m_worldMatrix;
		const float distance = -SlSimdMath::Dot3(SlSimdMath::SlVec(ms_positionToTrack) - SlSimdMath::SlVec(world.row[3]),
			SlSimdMath::SlVec(world.row[2])).X();
		nearStart = distance - ms_nearDistances[0];
		nearEnd = distance - ms_nearDistances[1];
		farStart = ms_farDistances[0] + distance;
		farEnd = distance + ms_farDistances[1];
	}
	else
	{
		nearStart = ms_nearDistances[0];
		nearEnd = ms_nearDistances[1];
		farStart = ms_farDistances[0];
		farEnd = ms_farDistances[1];
	}
	constants[12] = 1.0f / (nearEnd - nearStart);
	constants[13] = nearStart;
	constants[14] = ms_nearStrength;
	constants[156] = 1.0f / (farEnd - farStart);
	constants[157] = farStart;
	constants[158] = ms_farStrength;
	memcpy(constants + 148, ms_dofLerpScale, sizeof(ms_dofLerpScale));
	memcpy(constants + 152, ms_dofLerpBias, sizeof(ms_dofLerpBias));
	constants[16] = 0.0f;
	constants[17] = 0.5f / static_cast<float>(m_source->m_height);
	constants[0] = 1.0f / static_cast<float>(m_source->m_width);
	constants[1] = 1.0f / static_cast<float>(m_source->m_height);
	constants[4] = 1.0f / static_cast<float>(m_downsampled->m_width);
	constants[5] = 1.0f / static_cast<float>(m_downsampled->m_height);
	const SlCamera* const projection = m_sceneCamera->m_pCamera.Get();
	const float nearPlane = projection->m_near;
	const float farPlane = projection->m_far;
	constants[8] = farPlane / (farPlane - nearPlane);
	constants[9] = (-nearPlane * farPlane) / (farPlane - nearPlane);
	GetSampleOffsetsGaussBlur5x5(m_downsampled->m_width, m_downsampled->m_height, constants + 20, constants + 84, 1.0f);
	m_material->UnlockConstants(0);
}

// the work targets at half size (full with ms_bFullResolution) and the output at full size
void SlSceneDOFTask::SetTargets(SlRenderContext& context, const TexturePtr& source, const TexturePtr& depth, const TexturePtr& sceneTarget)
{
	const int shift = ms_bFullResolution == 0;
	const int height = static_cast<int>(source->m_height) >> shift;
	const int width = static_cast<int>(source->m_width) >> shift;
	m_downsampled = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_A16B16G16R16F, 1, 0);
	m_blurred = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_A16B16G16R16F, 1, 0);
	m_nearCoc = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_A16B16G16R16F, 1, 0);
	m_output = SlSceneTaskHelper_Platform::CreateRenderTarget(context, source->m_width, source->m_height, SlTextureFormat_A16B16G16R16F, 1, 0);
	m_source = source;
	m_depth = depth;
	m_renderTarget.m_colour[0].m_texture = sceneTarget;
	const unsigned int targetWidth = sceneTarget->m_width;
	const unsigned int targetHeight = sceneTarget->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = targetWidth;
	m_viewport.m_height = targetHeight;
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = targetWidth;
	m_viewport.m_scissorHeight = targetHeight;
}

// a quad over the target, its corners moved half a texel
void SlSceneDOFTask::DrawFullScreenQuad(SlRenderContext& context, const TexturePtr& target)
{
	SlTempPrimitiveCreationParams params;
	params.m_vertexCount = 4;
	params.m_indexCount = 6;
	params.m_declaration = m_vertexDeclaration;
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	float* vertices;
	unsigned short* indices;
	SlTempPrimitive_Platform* const platform = &primitive.m_platform;
	platform->Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
	vertices[0] = -1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[1] = 1.0f / static_cast<float>(target->m_height) + 1.0f;
	vertices[2] = 0.0f;
	vertices[3] = 0.0f;
	vertices[4] = 0.0f;
	vertices[5] = -1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[6] = 1.0f / static_cast<float>(target->m_height) - 1.0f;
	vertices[7] = 0.0f;
	vertices[8] = 0.0f;
	vertices[9] = 1.0f;
	vertices[10] = 1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[11] = 1.0f / static_cast<float>(target->m_height) + 1.0f;
	vertices[12] = 0.0f;
	vertices[13] = 1.0f;
	vertices[14] = 0.0f;
	vertices[15] = 1.0f - 1.0f / static_cast<float>(target->m_width);
	vertices[16] = 1.0f / static_cast<float>(target->m_height) - 1.0f;
	vertices[17] = 0.0f;
	vertices[18] = 1.0f;
	vertices[19] = 1.0f;
	indices[0] = 2;
	indices[1] = 1;
	indices[2] = 0;
	indices[3] = 3;
	indices[4] = 1;
	indices[5] = 2;
	platform->End(context);
}

// Each pass: the destination as render target with a viewport over all of it, the textures with
// their sampler states (filter 2 or, for the depth and the copy, 1; clamped), the material pass,
// no depth test or write, no culling, and a full screen quad.
void SlSceneDOFTask::DoDownsample(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &source);
	m_material->SetSamplerState(context, 0, sampler);
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	m_material->SetTexture(context, 1, &m_depth);
	m_material->SetSamplerState(context, 1, sampler);
	m_material->Set(context, 0, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, destination);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneDOFTask::DoGaussianBlur(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &source);
	m_material->SetSamplerState(context, 0, sampler);
	m_material->Set(context, 1, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, destination);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneDOFTask::DoDofNearCoc(SlRenderContext& context, const TexturePtr& downsampled, const TexturePtr& blurred, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &downsampled);
	m_material->SetSamplerState(context, 0, sampler);
	m_material->SetTexture(context, 1, &blurred);
	m_material->SetSamplerState(context, 1, sampler);
	m_material->Set(context, 2, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, destination);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneDOFTask::DoSmallBlur(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &source);
	m_material->SetSamplerState(context, 0, sampler);
	m_material->Set(context, 3, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, destination);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

// the source, the downsampled and blurred images and the depth combine into the output
void SlSceneDOFTask::DoApplyDepthOfField(SlRenderContext& context)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = m_output;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(m_source, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &m_source);
	m_material->SetSamplerState(context, 0, sampler);
	m_material->SetTexture(context, 1, &m_downsampled);
	m_material->SetSamplerState(context, 1, sampler);
	m_material->SetTexture(context, 2, &m_blurred);
	m_material->SetSamplerState(context, 2, sampler);
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	m_material->SetTexture(context, 3, &m_depth);
	m_material->SetSamplerState(context, 3, sampler);
	m_material->Set(context, 4, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, m_source);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

// a straight copy blended with the source factor One and the destination factor InvSrcAlpha
void SlSceneDOFTask::DoCopy(SlRenderContext& context, const TexturePtr& source, const TexturePtr& destination)
{
	SlRenderTarget target;
	target.m_colour[0].m_texture = destination;
	SlRenderer::SetRenderTarget(context, target, 0, 0);
	SlViewport viewport;
	SetupViewport(destination, viewport);
	SlRenderer::PushViewport(context, viewport);
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	m_material->SetTexture(context, 0, &source);
	m_material->SetSamplerState(context, 0, sampler);
	m_material->Set(context, 5, 0);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthEnable;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_DepthWriteEnable;
	state.m_bits.m_cullEnable = 1;
	state.m_bits2.m_cullEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullEnable;
	state.m_bits.m_cullCounterClockwise = 1;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_masks[0] |= SlRenderStateMask0_BlendEnable;
	state.m_bits.m_srcBlend = SlBlendFactor_One;
	state.m_bits2.m_srcBlend = 0;
	state.m_masks[0] |= SlRenderStateMask0_SrcBlend;
	state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state.m_bits2.m_destBlend = 0;
	state.m_masks[0] |= SlRenderStateMask0_DestBlend;
	SlRenderStateManager::PushState(context, state, 1);
	DrawFullScreenQuad(context, destination);
	SlRenderStateManager::PopState(context, 1);
	m_material->Unset(context);
	SlRenderer::PopViewport(context);
}

void SlSceneDOFTask::Process(SlRenderContext& context, SlSceneManager*)
{
	if (m_material.Get() == 0 || !ms_bEnabled)
	{
		return;
	}
	SlDisplay::BeginScene(context, 0);
	SetShaderConstants(context);
	DoDownsample(context, m_source, m_downsampled);
	DoGaussianBlur(context, m_downsampled, m_blurred);
	DoDofNearCoc(context, m_downsampled, m_blurred, m_nearCoc);
	DoSmallBlur(context, m_nearCoc, m_downsampled);
	DoApplyDepthOfField(context);
	DoCopy(context, m_output, m_source);
	SlDisplay::EndScene(context, 0);
}

// a scene task named "DOF" with nothing made yet
SlSceneDOFTask::SlSceneDOFTask()
{
	m_name = "DOF";
}

int SlSceneDOFTask::Id() const  // 0x0062D300
{
	return ClassId();
}

int SlSceneDOFTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneDOFTask::Id()) || id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// every resource of the task is dropped (in member order)
void SlSceneDOFTask::OnRefCount0()
{
	m_source.Reset();
	m_depth.Reset();
	m_material.Reset();
	m_binding.Reset();
	m_vertexDeclaration.Reset();
	m_downsampled.Reset();
	m_blurred.Reset();
	m_nearCoc.Reset();
	m_output.Reset();
}

// The targets, then the quad's vertex declaration (a position and a texture coordinate), the
// depth of field material, its binding of the material's shader to that declaration, no clear,
// and the viewport and scissor over the scene target.
void SlSceneDOFTask::Init(SlRenderContext& context, const TexturePtr& source, const TexturePtr& depth, const TexturePtr& sceneTarget)
{
	SetTargets(context, source, depth, sceneTarget);
	m_vertexDeclaration = SlVertexDeclaration_Create();
	SlVertexDeclaration* const declaration = m_vertexDeclaration.Get();
	SlVertexElement* const elements = declaration->SetNumElements(context, 2);
	elements[0].m_stream = 0;                                   // the position: three floats
	elements[0].m_offset = 0;
	elements[0].m_words[1] = 0x305;
	elements[1].m_stream = 0;                                   // the texture coordinate: two floats at 12
	elements[1].m_offset = 12;
	elements[1].m_type = 5;
	elements[1].m_count = 2;
	elements[1].m_usageAndIndex = 3;                         // usage 3 (texture coordinate), index 0
	declaration->Create(context);
	m_material = SlMaterial2_Allocate();
	SlMaterial2* const material = m_material.Get();
	{
		const DofMaterialPtr found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<13>::Calc("dof.material",
			kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		material->Instance(context, found);
	}
	m_binding = SlMaterialBinding_Create();
	{
		const SlResPtr<SlShader> shader = material->GetShader(context);
		m_binding->Create(context, shader, m_vertexDeclaration);
	}
	material->m_binding = m_binding;
	m_clear.m_flags = 0;
	const unsigned int width = sceneTarget->m_width;
	const unsigned int height = sceneTarget->m_height;
	m_viewport.m_x = 0;
	m_viewport.m_y = 0;
	m_viewport.m_width = static_cast<unsigned short>(width);
	m_viewport.m_height = static_cast<unsigned short>(height);
	m_viewport.m_scissorX = 0;
	m_viewport.m_scissorY = 0;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(width);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(height);
}
