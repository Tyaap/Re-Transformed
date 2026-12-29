#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlMaterial2_Platform.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlRender/Common/SlShader.h"
#include "SlMaterialRegistration_Platform.h"
#include <d3d9.h>

// The material's samplers go to their stages; the stages it no longer uses lose their sRGB-bound bit.
// With a valid technique and pass: the render states are pushed, each buffer the pass's programs read
// that is not uploaded yet goes to the device when setConstants is set (a buffer bound by hand wins over the material's), and
// the programs are set. "platform" is the material's m_platform, whose m_pMaterial is the material.
void SlMaterial2_Platform::Set(SlRenderContext& context, SlMaterial2_Platform* platform, unsigned int technique, unsigned int pass, bool setConstants)
{
	SlMaterial2* const* const owner = &platform->m_pMaterial;
	const SlMaterial2* const material = *owner;
	unsigned int stages = ~context.m_lockedStages & material->m_stageMask;
	const SlSampler* const* sampler = material->m_samplers;
	for (unsigned int i = 0; stages != 0 && i < 8; ++i)
	{
		if ((stages & 1) != 0)
		{
			const SlSampler* const bound = (*sampler)->m_pOwner;
			SlRenderContext_ApplySampler(context, bound->m_stage, &bound->m_state,
				bound->m_texture);
		}
		++sampler;
		stages >>= 1;
	}

	unsigned int unused = (material->m_stageMask ^ context.m_materialStages) & ~context.m_lockedStages & context.m_materialStages;
	for (unsigned int i = 0; unused != 0 && i < 8; ++i)
	{
		if ((unused & 1) != 0)
		{
			context.m_samplerBits[i].m_bits.m_depthCompare = 0;
		}
		unused >>= 1;
	}

	const SlShader* const shader = (*owner)->m_shader.Get();
	if (shader != 0 && technique < shader->m_entryCount && pass < shader->m_pEntries[technique].m_passCount)
	{
		const SlShaderPass& programs = shader->m_pEntries[technique].m_pPasses[pass];
		SlRenderStateManager::PushState(context, *(*owner)->m_pStates, 0);
		SlRenderStateManager::PushState(context, (*owner)->m_ppPassStates[technique][pass], 1);
		const unsigned int vertexSlots = shader->m_pVertexPrograms[programs.m_vertexProgram].m_constantSlots;
		const unsigned int pixelSlots = shader->m_pPixelPrograms[programs.m_pixelProgram].m_constantSlots;
		unsigned int vertexPending = ~context.m_vertexConstantsSet;
		unsigned int pixelPending = ~context.m_pixelConstantsSet;
		if (setConstants)
		{
			for (unsigned int slot = 0; slot < 8; ++slot)
			{
				const SlConstantBuffer* buffer = context.m_boundBuffers[slot];
				if (buffer == 0)
				{
					buffer = (*owner)->m_pConstantBuffers[slot];
				}
				if (buffer != 0)
				{
					if ((vertexSlots & (1 << slot) & vertexPending) != 0)
					{
						if (buffer->m_register < 0)
						{
							const char* const data = reinterpret_cast<const char*>(buffer->m_pData);
							const SlConstantRegisterRange* range = buffer->m_pRegisters->m_ranges;
							for (unsigned int count = buffer->m_pRegisters->m_count; count != 0; --count)
							{
								context.m_pDevice->SetVertexShaderConstantF(range->m_register, reinterpret_cast<const float*>(data + range->m_offset), range->m_count);
								++range;
							}
						}
						else
						{
							context.m_pDevice->SetVertexShaderConstantF(buffer->m_register, buffer->m_pData, buffer->m_size >> 4);
						}
						vertexPending &= ~(1 << slot);
					}
					if ((pixelSlots & (1 << slot) & pixelPending) != 0)
					{
						if (buffer->m_register < 0)
						{
							const char* const data = reinterpret_cast<const char*>(buffer->m_pData);
							const SlConstantRegisterRange* range = buffer->m_pRegisters->m_ranges;
							for (unsigned int count = buffer->m_pRegisters->m_count; count != 0; --count)
							{
								context.m_pDevice->SetPixelShaderConstantF(range->m_register, reinterpret_cast<const float*>(data + range->m_offset), range->m_count);
								++range;
							}
						}
						else
						{
							context.m_pDevice->SetPixelShaderConstantF(buffer->m_register, buffer->m_pData, buffer->m_size >> 4);
						}
						pixelPending &= ~(1 << slot);
					}
				}
			}
		}
		IDirect3DVertexShader9* const vertexShader = shader->m_pVertexPrograms[programs.m_vertexProgram].m_pVertexShader;
		context.m_pVertexShader = vertexShader;
		context.m_pDevice->SetVertexShader(vertexShader);
		IDirect3DPixelShader9* const pixelShader = shader->m_pPixelPrograms[programs.m_pixelProgram].m_pPixelShader;
		context.m_pPixelShader = pixelShader;
		context.m_pDevice->SetPixelShader(pixelShader);
		context.m_vertexConstantsSet |= ~vertexPending & context.m_boundMask;
		context.m_pixelConstantsSet |= ~pixelPending & context.m_boundMask;
		context.m_pMaterial = *owner;
		context.m_vertexConstantSlots = vertexSlots;
		context.m_pixelConstantSlots = pixelSlots;
	}
	context.m_materialStages = (*owner)->m_stageMask & ~context.m_lockedStages;
}
