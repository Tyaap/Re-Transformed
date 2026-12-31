// The layouts of the materials in the resource files: shaders, constant buffers, samplers, textures. And the list of all types.
#include "ResourceLayouts.h"
#include <map>
#include <vector>
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

namespace
{
	DC_MEMBERS(SlResourceHeader)
	{
		DC_PLAIN(SlResourceHeader, m_nameHash, 0x0),
		DC_POINTER(SlResourceHeader, m_pName, 0x4),
		DC_PLAIN(SlResourceHeader, m_refCount, 0x8),
	};
	DC_LAYOUT(SlResourceHeader, 0xC);

	// SlRender/Common/SlShader.h
	DC_MEMBERS(SlShaderPass)
	{
		DC_POINTER(SlShaderPass, m_pName, 0x0),
		DC_PLAIN(SlShaderPass, m_nameHash, 0x4),
		DC_PLAIN(SlShaderPass, m_vertexProgram, 0x8),
		DC_PLAIN(SlShaderPass, m_pixelProgram, 0xC),
	};
	DC_LAYOUT(SlShaderPass, 0x10);

	DC_MEMBERS(SlShaderEntry)
	{
		DC_POINTER(SlShaderEntry, m_pName, 0x0),
		DC_PLAIN(SlShaderEntry, m_nameHash, 0x4),
		DC_PLAIN(SlShaderEntry, m_passCount, 0x8),
		DC_ARRAY(SlShaderEntry, m_pPasses, 0xC, SlShaderPass, m_passCount),
	};
	DC_LAYOUT(SlShaderEntry, 0x10);

	DC_MEMBERS(SlShaderProgram)
	{
		DC_PLAIN(SlShaderProgram, m_sourceSize, 0x0),
		DC_PLAIN(SlShaderProgram, m_unknown4, 0x4),
		DC_PLAIN(SlShaderProgram, m_codeSize, 0x8),
		DC_POINTER(SlShaderProgram, m_pCode, 0xC),
		DC_PLAIN(SlShaderProgram, m_constantSlots, 0x10),
		DC_PLAIN(SlShaderProgram, m_unknown14, 0x14),
		DC_POINTER(SlShaderProgram, m_pProgram, 0x1C),
		DC_POINTER(SlShaderProgram, m_pVertexShader, 0x20),   // or m_pPixelShader
	};
	DC_LAYOUT(SlShaderProgram, 0x24);

	DC_MEMBERS(SlShader)
	{
		DC_PLAIN(SlShader, m_nameHash, 0x0),
		DC_POINTER(SlShader, m_pName, 0x4),
		DC_PLAIN(SlShader, m_refCount, 0x8),
		DC_PLAIN(SlShader, m_entryCount, 0xC),
		DC_ARRAY(SlShader, m_pEntries, 0x10, SlShaderEntry, m_entryCount),
		DC_PLAIN(SlShader, m_vertexProgramCount, 0x14),
		DC_ARRAY(SlShader, m_pVertexPrograms, 0x18, SlShaderProgram, m_vertexProgramCount),
		DC_PLAIN(SlShader, m_pixelProgramCount, 0x1C),
		DC_ARRAY(SlShader, m_pPixelPrograms, 0x20, SlShaderProgram, m_pixelProgramCount),
	};
	DC_LAYOUT(SlShader, 0x24);

	// SlRender/Common/SlConstantBuffer.h
	DC_MEMBERS(SlShaderConstantDesc)
	{
		DC_POINTER(SlShaderConstantDesc, m_pStructDesc, 0x0),   // one of the chunk's descriptions
		DC_PLAIN(SlShaderConstantDesc, m_nameOffset, 0x4),
		DC_PLAIN(SlShaderConstantDesc, m_nameHash, 0x8),
		DC_PLAIN(SlShaderConstantDesc, m_offset, 0xC),
		DC_PLAIN(SlShaderConstantDesc, m_size, 0x10),
		DC_PLAIN(SlShaderConstantDesc, m_columns, 0x12),
		DC_PLAIN(SlShaderConstantDesc, m_pad13, 0x13),
		DC_PLAIN(SlShaderConstantDesc, m_componentSize, 0x14),
		DC_PLAIN(SlShaderConstantDesc, m_arraySize, 0x16),
		DC_PLAIN(SlShaderConstantDesc, m_arrayStride, 0x18),
		DC_PLAIN(SlShaderConstantDesc, m_unknown1A, 0x1A),
		DC_PLAIN(SlShaderConstantDesc, m_type, 0x1E),
		DC_PLAIN(SlShaderConstantDesc, m_class, 0x1F),
	};
	DC_LAYOUT(SlShaderConstantDesc, 0x20);

	DC_MEMBERS(SlConstantBufferDesc)
	{
		DC_ARRAY(SlConstantBufferDesc, m_pMembers, 0x0, SlShaderConstantDesc, m_count),
		DC_POINTER(SlConstantBufferDesc, m_pNames, 0x4),
		DC_POINTER(SlConstantBufferDesc, m_pRegisters, 0x8),
		DC_POINTER(SlConstantBufferDesc, m_pNameHashes, 0xC),
		DC_PLAIN(SlConstantBufferDesc, m_count, 0x10),
		DC_PLAIN(SlConstantBufferDesc, m_dataSize, 0x12),
		DC_PLAIN(SlConstantBufferDesc, m_unknown14, 0x14),
		DC_PLAIN(SlConstantBufferDesc, m_unknown18, 0x18),
		DC_PLAIN(SlConstantBufferDesc, m_unknown1C, 0x1C),
	};
	DC_LAYOUT(SlConstantBufferDesc, 0x20);

	DC_MEMBERS(SlConstantBufferDescChunk)
	{
		DC_PLAIN(SlConstantBufferDescChunk, m_nameHash, 0x0),
		DC_POINTER(SlConstantBufferDescChunk, m_pName, 0x4),
		DC_PLAIN(SlConstantBufferDescChunk, m_refCount, 0x8),
		DC_PLAIN(SlConstantBufferDescChunk, m_unknownC, 0xC),
		DC_PLAIN(SlConstantBufferDescChunk, m_descCount, 0xD),
		DC_POINTER(SlConstantBufferDescChunk, m_pMembers, 0x10),
		DC_PLAIN(SlConstantBufferDescChunk, m_unknown14, 0x14),
		DC_TRAILING(SlConstantBufferDescChunk, m_descs, 0x20, SlConstantBufferDesc, m_descCount),
	};
	DC_LAYOUT(SlConstantBufferDescChunk, 0x40);

	DC_MEMBERS(SlConstantBufferDescRef)
	{
		DC_POINTER(SlConstantBufferDescRef, m_chunk, 0x0),
		DC_POINTER(SlConstantBufferDescRef, m_pDesc, 0x4),
	};
	DC_LAYOUT(SlConstantBufferDescRef, 0x8);

	DC_MEMBERS(SlConstantBuffer_Platform)
	{
		DC_POINTER(SlConstantBuffer_Platform, m_pBuffer, 0x0),
	};
	DC_LAYOUT(SlConstantBuffer_Platform, 0x4);

	DC_MEMBERS(SlConstantBuffer)
	{
		DC_BASE(SlResourceHeader),
		DC_NESTED(SlConstantBuffer, m_desc, 0xC, SlConstantBufferDescRef),
		DC_PLAIN(SlConstantBuffer, m_slot, 0x14),
		DC_PLAIN(SlConstantBuffer, m_size, 0x18),
		DC_PLAIN(SlConstantBuffer, m_locked, 0x1C),
		DC_POINTER(SlConstantBuffer, m_pData, 0x20),
		DC_NESTED(SlConstantBuffer, m_platform, 0x24, SlConstantBuffer_Platform),
		DC_PLAIN(SlConstantBuffer, m_register, 0x28),
		DC_POINTER(SlConstantBuffer, m_pRegisters, 0x2C),
	};
	DC_LAYOUT(SlConstantBuffer, 0x30);

	// SlRender/Common/SlTexture.h
	DC_MEMBERS(SlTexture_Platform)
	{
		DC_POINTER(SlTexture_Platform, m_pOwner, 0x0),
		DC_POINTER(SlTexture_Platform, m_pTexture, 0x4),    // one device texture, by its kind
		DC_POINTER(SlTexture_Platform, m_pSurface, 0x8),
		DC_POINTER(SlTexture_Platform, m_pSurfaceC, 0xC),   // or m_pLockCopy
		DC_PLAIN(SlTexture_Platform, m_pool, 0x10),
		DC_PLAIN(SlTexture_Platform, m_usage, 0x14),
		DC_PLAIN(SlTexture_Platform, m_imageSize, 0x18),
		DC_POINTER(SlTexture_Platform, m_pImage, 0x1C),
	};
	DC_LAYOUT(SlTexture_Platform, 0x20);

	DC_MEMBERS(SlTexture)
	{
		DC_BASE(SlResourceHeader),
		DC_PLAIN(SlTexture, m_width, 0xC),
		DC_PLAIN(SlTexture, m_height, 0x10),
		DC_PLAIN(SlTexture, m_depth, 0x14),
		DC_PLAIN(SlTexture, m_format, 0x18),
		DC_PLAIN(SlTexture, m_arraySize, 0x1C),
		DC_PLAIN(SlTexture, m_cubeMap, 0x20),
		DC_NESTED(SlTexture, m_platform, 0x24, SlTexture_Platform),
	};
	DC_LAYOUT(SlTexture, 0x44);

	// SlRender/Common/SlSampler.h
	DC_MEMBERS(SlSampler)
	{
		DC_BASE(SlResourceHeader),
		DC_POINTER(SlSampler, m_texture, 0xC),
		DC_PLAIN(SlSampler, m_stage, 0x10),
		DC_PLAIN(SlSampler, m_state, 0x14),
		DC_POINTER(SlSampler, m_pOwner, 0x1C),
		DC_PLAIN(SlSampler, m_unknown20, 0x20),
	};
	DC_LAYOUT(SlSampler, 0x28);

	// SlRender/Common/SlMaterial2.h
	DC_MEMBERS(SlMaterial2_Platform)
	{
		DC_POINTER(SlMaterial2_Platform, m_pMaterial, 0x0),
	};
	DC_LAYOUT(SlMaterial2_Platform, 0x4);

	DC_MEMBERS(SlMaterial2)
	{
		DC_BASE(SlResourceHeader),
		DC_POINTER(SlMaterial2, m_shader, 0xC),
		DC_POINTER(SlMaterial2, m_binding, 0x10),
		DC_PLAIN(SlMaterial2, m_stateCount, 0x14),
		DC_POINTER(SlMaterial2, m_pStates, 0x18),
		DC_POINTER_TABLE(SlMaterial2, m_ppPassStates, 0x1C),   // one per technique of the shader
		DC_PLAIN(SlMaterial2, m_samplerCount, 0x20),
		DC_ARRAY(SlMaterial2, m_pSamplerArray, 0x24, SlSampler, m_samplerCount),
		DC_PLAIN(SlMaterial2, m_stageMask, 0x28),
		DC_POINTER(SlMaterial2, m_samplers, 0x2C),
		DC_PLAIN(SlMaterial2, m_bufferCount, 0x4C),
		DC_ARRAY(SlMaterial2, m_pBuffers, 0x50, SlConstantBuffer, m_bufferCount),
		DC_POINTER(SlMaterial2, m_pConstantBuffers, 0x54),
		DC_NESTED(SlMaterial2, m_platform, 0x74, SlMaterial2_Platform),
	};
	DC_LAYOUT(SlMaterial2, 0x78);

	constexpr DataConvert::Member kPointer_Members[] =
	{
		DataConvert::MakePointer<void*, 0, 0>(0, DataConvert::kCount_None, 0),
	};

	const DataConvert::SetupPointerTable* const kAllLayouts[] =
	{
		&kSlResourceHeader, &kSlShaderPass, &kSlShaderEntry, &kSlShaderProgram, &kSlShader, &kSlShaderConstantDesc,
		&kSlConstantBufferDesc,
		&kSlConstantBufferDescChunk, &kSlConstantBufferDescRef, &kSlConstantBuffer_Platform, &kSlConstantBuffer, &kSlSampler,
		&kSlMaterial2_Platform, &kSlMaterial2, &kSlTexture_Platform, &kSlTexture, &DataConvert::g_PointerLayout,
	};

	// the nodes and models by the hash that is their chunks' type
	std::map<unsigned int, const DataConvert::SetupPointerTable*> CollectTypes()
	{
		std::map<unsigned int, const DataConvert::SetupPointerTable*> types;
		unsigned int count;
		const DataConvert::ResourceType* list = DataConvert::GetNodeTypes(&count);
		for (unsigned int i = 0; i < count; ++i)
		{
			types[FnvHashString(list[i].m_pName) >> 4] = list[i].m_pLayout;
		}
		list = DataConvert::GetModelTypes(&count);
		for (unsigned int i = 0; i < count; ++i)
		{
			types[FnvHashString(list[i].m_pName) >> 4] = list[i].m_pLayout;
		}
		return types;
	}
}

const DataConvert::SetupPointerTable DataConvert::g_PointerLayout = DataConvert::MakeLayout<void*, 4>("pointer table", kPointer_Members);

const DataConvert::SetupPointerTable* DataConvert::FindResourceLayout(unsigned int type)
{
	if (type == SlStringIdHash<9>::Calc("SlShader", kFnvOffsetBasis) >> 4)
	{
		return &kSlShader;
	}
	if (type == SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4)
	{
		return &kSlMaterial2;
	}
	if (type == SlStringIdHash<21>::Calc("SlConstantBufferDesc", kFnvOffsetBasis) >> 4)
	{
		return &kSlConstantBufferDescChunk;
	}
	if (type == SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4)
	{
		return &kSlTexture;
	}
	static const std::map<unsigned int, const SetupPointerTable*> types = CollectTypes();
	const std::map<unsigned int, const SetupPointerTable*>::const_iterator it = types.find(type);
	return it != types.end() ? it->second : 0;
}

const DataConvert::SetupPointerTable* const* DataConvert::GetAllLayouts(unsigned int* count)
{
	static std::vector<const SetupPointerTable*> all;
	if (all.empty())
	{
		all.assign(kAllLayouts, kAllLayouts + sizeof(kAllLayouts) / sizeof(kAllLayouts[0]));
		const std::map<unsigned int, const SetupPointerTable*> types = CollectTypes();
		for (std::map<unsigned int, const SetupPointerTable*>::const_iterator it = types.begin(); it != types.end(); ++it)
		{
			all.push_back(it->second);
		}
	}
	*count = static_cast<unsigned int>(all.size());
	return &all[0];
}
