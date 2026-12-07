#pragma once
// Hand-written: the water shaders' texture helpers (recon/Libraries/Water/Common/WaterUtils.cpp). Each
// water shader definition names four textures by hash (+0x80 cube map, +0x84 depth fog, +0x88
// normal map, +0x8C flow map; edited as attributes) and keeps the texture nodes they resolve to
// (SePtr<SeDefinitionTextureNode>, four in a row). The names are descriptive.
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeMaterial.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"

class SeDefinitionTextureNode;
class SlMaterial2;
class SlRenderContext;

// a texture's file name kept for the editor (an SlStringT; it takes 0x20 bytes,
// two words after the string, see Libraries/Race/Source/RacingGame/WeaponFxClasses.h).
struct WaterShaderTextureName
{
	SlStringT<char> m_name;
};

// the texture definition named by a hash, found through the texture manager (none for hash 0)
int WaterUtils_ResolveTextureNode(SePtr<SeDefinitionTextureNode>& node, const unsigned int& hash);   // 0x004544D0
// whether a resolved node's texture exists, asking the node to load it first when it does not
int WaterUtils_IsTextureLoaded(const SePtr<SeDefinitionTextureNode>& node);     // 0x00452B20
// puts a node's texture (none for no node) into a material's sampler when it changed
void WaterUtils_SetMaterialTexture(const SePtr<SeDefinitionTextureNode>& node, SlRenderContext& context,
	SlResPtr<SlMaterial2>& material, unsigned int sampler);   // 0x00461760

// a material's shader constant block (the material's +0x58: +0x1C is set while the block is
// written, the floats are reached through +0x24 -> +0x20); none when the material has no block
inline float* WaterUtils_BeginBlock(SlConstantBuffer* block)
{
	if (block == 0)
	{
		return 0;
	}
	block->m_locked = 1;
	return block->m_platform.m_pBuffer->m_pData;
}

inline void WaterUtils_EndBlock(SlConstantBuffer* block)
{
	if (block != 0)
	{
		block->m_locked = 0;
	}
}

inline float* WaterUtils_BeginConstants(SlMaterial2* material)
{
	return WaterUtils_BeginBlock(material->m_pConstantBuffers[1]);
}

inline void WaterUtils_EndConstants(SlMaterial2* material)
{
	WaterUtils_EndBlock(material->m_pConstantBuffers[1]);
}

// a texture's texel size and size into six constants: 1/width, 0, 0, 1/height, width, height
// (SlTexture +0xC width, +0x10 height)
inline void WaterUtils_WriteTextureSize(float* constants, const SlTexture* texture)
{
	const float width = static_cast<float>(texture->m_width);
	const float height = static_cast<float>(texture->m_height);
	constants[0] = 1.0f / width;
	constants[1] = 0.0f;
	constants[2] = 0.0f;
	constants[3] = 1.0f / height;
	constants[4] = width;
	constants[5] = height;
}

// the pixel constant block (the material's +0x54), as the vertex one above
inline float* WaterUtils_BeginPixelConstants(SlMaterial2* material)
{
	return WaterUtils_BeginBlock(material->m_pConstantBuffers[0]);
}

inline void WaterUtils_EndPixelConstants(SlMaterial2* material)
{
	WaterUtils_EndBlock(material->m_pConstantBuffers[0]);
}

// the colour passes read the view being rendered (context +0x9D0): its camera (+0xB0; near
// +0x228, far +0x22C), refraction texture (+0x1B4) and depth texture (+0x1C0)
// a view texture into a material sampler; its size is kept for the half-texel offsets
inline void WaterUtils_SetViewTexture(SlRenderContext& context, SlMaterial2* material, unsigned int sampler,
	const SlResPtr<SlTexture>& texture, float& width, float& height)
{
	if (texture.Get() == 0)
	{
		return;
	}
	SlSampler* const slot = material->m_samplers[sampler];
	if (slot != 0)
	{
		slot->SetTexture(context, texture);
	}
	width = static_cast<float>(texture->m_width);
	height = static_cast<float>(texture->m_height);
}

// the camera's depth reconstruction: far / (far - near), -far x near / (far - near)
inline void WaterUtils_DepthParams(const SeInstanceCameraNode* camera, float& scale, float& offset)
{
	const float nearPlane = camera->m_nearPlane;
	const float farPlane = camera->m_farPlane;
	const float range = farPlane - nearPlane;
	scale = farPlane / range;
	offset = -farPlane * nearPlane / range;
}

// the material manager's clock
inline const float* WaterUtils_MaterialTime()
{
	return &SeMaterialManager::ms_pSE_RTTI_SINGLETON->m_renderTime.X();
}

// applies a sampler state change to one of a shader material's samplers
inline void WaterUtils_ApplySampler(SlSampler* sampler, const SlSamplerState& state)
{
	if (sampler != 0)
	{
		const unsigned int bits0 = sampler->m_state.m_values[0];
		const unsigned int bits1 = sampler->m_state.m_values[1];
		sampler->m_state.m_values[0] = bits0 ^ (bits0 ^ state.m_values[0]) & state.m_masks[0];
		sampler->m_state.m_values[1] = bits1 ^ (bits1 ^ state.m_values[1]) & state.m_masks[1];
	}
}

// the render states of a water material: pass 1 (the depth pass), then pass 2 (colour); the state
// of the colour pass is left in state for materials with more passes
inline void WaterUtils_SetPassStates(SlRenderState& state, const SlResPtr<SlMaterial2>& material)
{
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 1;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_colourWriteMask = 0;
	state.m_bits2.m_colourWriteMask = 0;
	state.m_bits.m_colourWriteMask1 = 0;
	state.m_bits2.m_colourWriteMask1 = 0;
	state.m_bits.m_colourWriteMask2 = 0;
	state.m_bits2.m_colourWriteMask2 = 0;
	state.m_bits.m_colourWriteMask3 = 0;
	state.m_bits2.m_colourWriteMask3 = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	state.m_masks[0] = 0xC000000;
	state.m_masks[1] = 0x3FFFC000;
	if (material->m_stateCount > 1)
	{
		material->m_pStates[1].Set(state);
	}
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_blendEnable = 0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_alphaTestEnable = 0;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_masks[1] = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	state.m_masks[0] = 0x4C00000F;
	if (material->m_stateCount > 2)
	{
		material->m_pStates[2].Set(state);
	}
}

// one texture of OnPostLoadResolve: resolved by name when not yet, then loaded
inline int WaterUtils_TextureReady(SePtr<SeDefinitionTextureNode>& node, const unsigned int& hash)
{
	if (node.Get() == 0 && WaterUtils_ResolveTextureNode(node, hash) == 0)
	{
		return 0;
	}
	return WaterUtils_IsTextureLoaded(node);
}
