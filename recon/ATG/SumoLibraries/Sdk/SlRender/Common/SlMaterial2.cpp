// A material: eight samplers, its constant buffer records (SlConstantBuffer.h) and its platform
// part. Setting a pass hands it to the platform; unsetting drops the two render states the
// material pushed and forgets the context's current material. A sampler state is applied under
// its masks.
#include "SlRender/Common/SlMaterial2.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlRenderStateManager.h"
#include "SlRender/Common/SlSampler.h"
#include "SlTexture.h"
#include "SlConstantBuffer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"  // FindResourceByHash
#include <new>
#include "SlRenderAllocator.h"
#include "SlInterlocked.h"
#include "SlResourceCounter.h"
#include "SlShader.h"
#include <string.h>
#include "SlMaterialBinding.h"
#include "SlRenderState.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRender/PcDx9/SlMaterialRegistration_Platform.h"

namespace
{
	const unsigned int kNumSamplers = 8;
}

void SlMaterial2::Set(SlRenderContext& context, unsigned int pass, unsigned int flags)
{
	SlMaterial2_Platform::Set(context, &m_platform, pass, flags, false);
}

void SlMaterial2::Unset(SlRenderContext& context)
{
	if (context.m_pMaterial == 0)
	{
		return;
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderStateManager::PopState(context, 1);
	context.m_pMaterial = 0;
	context.m_vertexConstantSlots = 0;
	context.m_pixelConstantSlots = 0;
}

// the material of that name hash, instanced into this one (a warning when there is none)
void SlMaterial2::Instance(SlRenderContext& context, unsigned int hash)
{
	const SlResPtr<SlMaterial2> found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(hash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	if (found.IsValid())
	{
		Instance(context, found);
	}
	else
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlMaterial2.cpp", 0x86);
		SlDebugPrintf(SlDebugLevel_Error, "SlMaterial2::Instance() Could not find material for hash #%08x", hash);
	}
}

void SlMaterial2::SetTexture(SlRenderContext& context, unsigned int slot, const void* texture)
{
	if (slot < kNumSamplers && m_samplers[slot] != 0)
	{
		m_samplers[slot]->SetTexture(context, *static_cast<const SlResPtr<SlTexture> *>(texture));
	}
}

// every sampler showing the texture lets it go
void SlMaterial2::RemoveTexture(SlRenderContext& context, const SlResPtr<SlTexture>& texture)
{
	for (unsigned int i = 0; i < kNumSamplers; ++i)
	{
		SlSampler* const sampler = m_samplers[i];
		if (sampler != 0 && sampler->m_texture.Get() == texture.Get())
		{
			sampler->SetTexture(context, SlResPtr<SlTexture>());
		}
	}
}

// the state's bits replace the sampler's under its masks
void SlMaterial2::SetSamplerState(SlRenderContext&, unsigned int slot, const SlSamplerState& state)
{
	if (slot >= kNumSamplers)
	{
		return;
	}
	SlSampler* const sampler = m_samplers[slot];
	if (sampler == 0)
	{
		return;
	}
	sampler->m_state.m_values[0] &= ~state.m_masks[0];
	sampler->m_state.m_values[1] &= ~state.m_masks[1];
	sampler->m_state.m_values[0] |= state.m_masks[0] & state.m_values[0];
	sampler->m_state.m_values[1] |= state.m_values[1] & state.m_masks[1];
}

// the constant buffer member of that name hash (its buffer index through *buffer, -1 when none)
const SlShaderConstantDesc* SlMaterial2::FindBufferMember(SlRenderContext&, unsigned int hash, unsigned int* buffer) const
{
	const SlConstantBuffer* record = m_pBuffers;
	for (unsigned int i = 0; i < m_bufferCount; ++i, ++record)
	{
		const SlConstantBufferDesc* const table = record->m_desc.m_pDesc;
		if (table == 0)
		{
			continue;
		}
		const SlShaderConstantDesc* const member = table->FindMemberByHash(hash);
		if (member != 0)
		{
			*buffer = record->m_slot;
			return member;
		}
	}
	*buffer = 0xFFFFFFFF;
	return 0;
}

// A new material (0x78 bytes, 16-byte aligned, from the render allocator) handed back counted,
// and one of the material's eight constant buffers counted (empty for an index past the eighth).
SlResPtr<SlMaterial2> SlMaterial2_Allocate()
{
	void* const memory = g_SlRenderAllocator.Alloc(0x78, 0x10);
	SlMaterial2* const material = new (memory) SlMaterial2();
	return SlResPtr<SlMaterial2>(material);
}

SlResPtr<SlConstantBuffer> SlMaterial2::GetConstantBuffer(unsigned int index) const
{
	if (index < 8)
	{
		return SlResPtr<SlConstantBuffer>(m_pConstantBuffers[index]);
	}
	return SlResPtr<SlConstantBuffer>();
}

SlResourceCounter g_SlSamplerCounter("SlSampler");  // 0x00EBFFD0

// A material's samplers and constant buffer records, made and destroyed as arrays. A buffer
// description whose count runs out is freed.
void SlSamplerArray_Destroy(SlRenderAllocator* allocator, void* memory, unsigned int count)
{
	if (memory == 0)
	{
		return;
	}
	SlSampler* const samplers = static_cast<SlSampler*>(memory);
	for (unsigned int i = 0; i < count; ++i)
	{
		samplers[i].~SlSampler();
	}
	allocator->Free(memory);
}

void SlConstantBufferArray_Destroy(SlRenderAllocator* allocator, void* memory, unsigned int count)
{
	if (memory == 0)
	{
		return;
	}
	SlConstantBuffer* const buffers = static_cast<SlConstantBuffer*>(memory);
	for (unsigned int i = 0; i < count; ++i)
	{
		buffers[i].~SlConstantBuffer();
	}
	allocator->Free(memory);
}

// each buffer constructed in place (empty, its platform part pointing back at it); the PC passes
// the count in EAX
void* SlConstantBufferArray_Construct(unsigned int count, void* memory)
{
	SlConstantBuffer* const buffers = static_cast<SlConstantBuffer*>(memory);
	for (unsigned int i = 0; i < count; ++i)
	{
		new (&buffers[i]) SlConstantBuffer();
	}
	return memory;
}

// each sampler starts empty with the default state bits (0xD492 in the low 20); the PC passes the
// count in EAX
void* SlSamplerArray_Construct(unsigned int count, void* memory)
{
	SlSampler* const samplers = static_cast<SlSampler*>(memory);
	for (unsigned int i = 0; i < count; ++i)
	{
		new (&samplers[i]) SlSampler();
	}
	return memory;
}

// The material's shader, counted.
SlResPtr<SlShader> SlMaterial2::GetShader(SlRenderContext&) const
{
	return m_shader;
}

// one of the eight samplers, none past them
SlResPtr<SlSampler> SlMaterial2::GetSampler(SlRenderContext&, unsigned int index) const
{
	if (index < 8 && m_samplers[index] != 0)
	{
		return SlResPtr<SlSampler>(m_samplers[index]);
	}
	return SlResPtr<SlSampler>();
}

// the texture of one of the eight samplers, none past them or for an empty sampler
SlResPtr<SlTexture> SlMaterial2::GetTexture(SlRenderContext&, unsigned int index) const
{
	if (index < 8)
	{
		const SlSampler* const sampler = m_samplers[index];
		if (sampler != 0)
		{
			return sampler->m_texture;
		}
	}
	return SlResPtr<SlTexture>();
}

// a material instance's record from the one it was made from: the description is shared, the
// data is its own copy
void SlConstantBuffer::CopyFrom(const SlResPtr<SlConstantBuffer>& source)
{
	m_nameHash = source->m_nameHash;
	m_desc = source->m_desc;
	m_slot = source->m_slot;
	m_size = source->m_size;
	m_locked = 0;
	if (source->m_pData == 0)
	{
		m_pData = 0;
	}
	else
	{
		m_pData = static_cast<float*>(g_SlRenderAllocator.Alloc(m_size, 0x10));
		if (m_pData != 0)
		{
			if (source->m_pData == 0)
			{
				memset(m_pData, 0, m_size);
			}
			else
			{
				memcpy(m_pData, source->m_pData, m_size);
			}
		}
	}
	m_register = source->m_register;
	m_pRegisters = source->m_pRegisters;
}

void SlMaterial2::SetBinding(SlRenderContext&, const SlResPtr<SlMaterialBinding>& binding)
{
	m_binding = binding;
}

// A material starts empty, its platform part knowing the material.
SlMaterial2::SlMaterial2()
{
	m_stateCount = 0;
	m_pStates = 0;
	m_ppPassStates = 0;
	m_samplerCount = 0;
	m_pSamplerArray = 0;
	m_stageMask = 0;
	m_bufferCount = 0;
	m_pBuffers = 0;
	m_platform.m_pMaterial = this;
	for (int i = 0; i < 8; ++i)
	{
		m_samplers[i] = 0;
	}
	for (int i = 0; i < 8; ++i)
	{
		m_pConstantBuffers[i] = 0;
	}
}

// The render states, the samplers and the buffer records go back to the render allocator; the
// binding and the shader lose a reference.
SlMaterial2::~SlMaterial2()
{
	if (m_pStates != 0)
	{
		g_SlRenderAllocator.Free(m_pStates);
	}
	SlSamplerArray_Destroy(&g_SlRenderAllocator, m_pSamplerArray, m_samplerCount);
	SlConstantBufferArray_Destroy(&g_SlRenderAllocator, m_pBuffers, m_bufferCount);
	if (m_ppPassStates != 0)
	{
		g_SlRenderAllocator.Free(m_ppPassStates);
	}
}

void SlMaterial2_PlatformRegister(SlMaterial2* material, SlRenderContext* context)
{
	for (int i = 0; i < 8; ++i)
	{
		if (material->m_samplers[i] != 0)
		{
			InterlockedIncrement(&g_SlSamplerCounter.m_count);
			SlRenderContext_SetupSamplerTables(context);
		}
	}
	for (int i = 0; i < 8; ++i)
	{
		SlConstantBuffer* const buffer = material->m_pConstantBuffers[i];
		if (buffer != 0)
		{
			const SlConstantBufferDesc* const desc = buffer->m_platform.m_pBuffer->m_desc.m_pDesc;
			buffer->m_pRegisters = desc != 0 ? desc->m_pRegisters : 0;
		}
	}
}

void SlMaterial2::Instance(SlRenderContext&, const SlResPtr<SlMaterial2>& source)
{
	if (source.Get() == 0)
	{
		return;
	}
	m_pName = source->m_pName;
	m_nameHash = source->m_nameHash;
	m_shader = source->m_shader;
	m_binding = source->m_binding;

	const unsigned int stateCount = source->m_stateCount;
	m_stateCount = stateCount;
	SlRenderState* states = 0;
	if (stateCount != 0)
	{
		states = static_cast<SlRenderState*>(g_SlRenderAllocator.Alloc(stateCount * sizeof(SlRenderState), 0x10));
		if (states != 0)
		{
			for (unsigned int i = 0; i < stateCount; ++i)
			{
				new (&states[i]) SlRenderState();
			}
		}
	}
	m_pStates = states;
	m_ppPassStates = m_shader->m_entryCount != 0
		? static_cast<SlRenderState**>(g_SlRenderAllocator.Alloc(m_shader->m_entryCount * sizeof(SlRenderState*), 0x10))
		: 0;

	const unsigned int samplerCount = source->m_samplerCount;
	m_samplerCount = samplerCount;
	void* samplerMemory;
	m_pSamplerArray = samplerCount != 0 && (samplerMemory = g_SlRenderAllocator.Alloc(samplerCount * sizeof(SlSampler), 0x10)) != 0
		? static_cast<SlSampler*>(SlSamplerArray_Construct(samplerCount, samplerMemory))
		: 0;
	m_stageMask = source->m_stageMask;

	const unsigned int bufferCount = source->m_bufferCount;
	m_bufferCount = bufferCount;
	void* bufferMemory;
	m_pBuffers = bufferCount != 0 && (bufferMemory = g_SlRenderAllocator.Alloc(bufferCount * sizeof(SlConstantBuffer), 0x10)) != 0
		? static_cast<SlConstantBuffer*>(SlConstantBufferArray_Construct(bufferCount, bufferMemory))
		: 0;

	for (unsigned int i = 0; i < m_samplerCount; ++i)
	{
		InterlockedIncrement(&m_pSamplerArray[i].m_refCount);
		SlSampler_CopyFrom(m_pSamplerArray[i], SlResPtr<SlSampler>(&source->m_pSamplerArray[i]));
		m_samplers[m_pSamplerArray[i].m_stage] = &m_pSamplerArray[i];
	}
	for (unsigned int i = 0; i < m_stateCount; ++i)
	{
		m_pStates[i] = source->m_pStates[i];
	}
	SlRenderState* passStates = m_pStates + 1;
	for (unsigned int i = 0; i < m_shader->m_entryCount; ++i)
	{
		m_ppPassStates[i] = passStates;
		const SlShaderEntry* const entry = i < m_shader->m_entryCount ? &m_shader->m_pEntries[i] : 0;
		passStates += entry->m_passCount;
	}
	for (unsigned int i = 0; i < m_bufferCount; ++i)
	{
		SlConstantBuffer& buffer = m_pBuffers[i];
		SlResPtr<SlConstantBuffer>::AddRef(&buffer);
		buffer.CopyFrom(SlResPtr<SlConstantBuffer>(&source->m_pBuffers[i]));
		m_pConstantBuffers[buffer.m_slot] = &buffer;
	}
}
