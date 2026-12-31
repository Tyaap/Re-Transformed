// Tests the data conversion library (recon\Libraries\DataConvert) on the four materials and the texture built into the renderer.
// Built for x86 the files' layouts are the build's own, so converting must give the same bytes back; built for x64 the
// converted materials are relocated and read through the engine's classes, and compared with the file's values.
#include "Libraries/DataConvert/Common/DataConvert.h"
#include "Libraries/DataConvert/Common/DataLayout.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlShader.h"
#include "SlResourceDatabase/Common/SlResourceFile.h"
#include "test_data_convert.h"
#include <stdio.h>
#include <string.h>
#include <vector>

extern unsigned int simple_material_cpu_size, simpletex_material_cpu_size, clearfp_material_cpu_size, simpletex2x_material_cpu_size;
extern unsigned char simple_material_cpu_data[], simpletex_material_cpu_data[], clearfp_material_cpu_data[], simpletex2x_material_cpu_data[];

// the renderer's built-in texture (missingtexture, SlRenderer_Platform.cpp, which needs the device to build)
static unsigned char g_missingTexture[0x180] =
{
	0xD6, 0xD1, 0x82, 0x0C, 0x22, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x6A, 0x00, 0x00, 0x00,
	0x00, 0x0C, 0x00, 0x00, 0x38, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
	0xC8, 0xB7, 0x3F, 0x7F, 0x44, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x0B, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x6D, 0x69, 0x73, 0x73, 0x69, 0x6E, 0x67, 0x74, 0x65, 0x78, 0x74, 0x75,
	0x72, 0x65, 0x2E, 0x6D, 0x69, 0x73, 0x73, 0x69, 0x6E, 0x67, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72,
	0x65, 0x2E, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xB1, 0x11, 0xB4, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x03, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
	0x10, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static int g_checks, g_failed;
void Check(bool ok, const char* what, const char* where)
{
	++g_checks;
	if (!ok)
	{
		++g_failed;
		printf("FAILED: %s: %s\n", where, what);
	}
}

unsigned int FileSize(const DataConvert::Member& m)
{
	return static_cast<unsigned int>(m.m_kind == DataConvert::kMember_Pointer ? m.m_size / sizeof(void*) * 4
		: m.m_kind == DataConvert::kMember_Nested ? m.m_size / m.m_pLayout->m_size * m.m_pLayout->m_fileSize : m.m_size);
}

// every byte of a class belongs to one member, in the files and (but for padding) in this build
static void CheckLayouts(const DataConvert::SetupPointerTable* const* all, unsigned int count)
{
	for (unsigned int i = 0; i < count; ++i)
	{
		const char* const where = all[i]->m_pName;
		unsigned int file = 0;
		size_t here = 0;
		for (unsigned int k = 0; k < all[i]->m_memberCount; ++k)
		{
			const DataConvert::Member& m = all[i]->m_pMembers[k];
			CHECK(m.m_fileOffset == file || (m.m_fileOffset > file && m.m_fileOffset - file < 16));   // padding, up to a vector's
			CHECK(m.m_offset >= here && m.m_offset - here < 16);
			file = m.m_fileOffset + FileSize(m);
			here = m.m_offset + m.m_size;
		}
		CHECK(file <= all[i]->m_fileSize && all[i]->m_fileSize - file < 16);   // padding at the end
		CHECK(here <= all[i]->m_size && all[i]->m_size - here < 16);
	}
}

typedef std::vector<SlResourceChunk*> Chunks;
static Chunks Walk(void* data, unsigned int size)
{
	Chunks chunks;
	for (unsigned int at = 0; at < size;)
	{
		SlResourceChunk* const chunk = reinterpret_cast<SlResourceChunk*>(static_cast<char*>(data) + at);
		SlResourceChunk* const relocs = reinterpret_cast<SlResourceChunk*>(reinterpret_cast<char*>(chunk) + chunk->m_size);
		chunks.push_back(chunk);
		at += chunk->m_size + relocs->m_size;
	}
	return chunks;
}

static unsigned int Word(const SlResourceChunk* chunk, unsigned int offset)
{
	unsigned int value;
	memcpy(&value, reinterpret_cast<const char*>(chunk->m_data) + offset, 4);
	return value;
}
static const char* Text(const SlResourceChunk* chunk, unsigned int slot)
{
	return reinterpret_cast<const char*>(chunk->m_data) + Word(chunk, slot);
}

// the offsets into the data made pointers; what leads elsewhere stays a number
static void Relocate(SlResourceChunk* chunk)
{
	SlResourceChunk* const relocs = reinterpret_cast<SlResourceChunk*>(reinterpret_cast<char*>(chunk) + chunk->m_size);
	const SlResourceReloc* const list = reinterpret_cast<const SlResourceReloc*>(&relocs->m_data[1]);
	for (unsigned int i = 0; i < relocs->m_data[0]; ++i)
	{
		if ((list[i].m_flags & kReloc_KindMask) == kReloc_Offset && (list[i].m_flags & kReloc_TypeMask) == 0)
		{
			*reinterpret_cast<size_t*>(reinterpret_cast<char*>(chunk->m_data) + list[i].m_offset) += reinterpret_cast<size_t>(chunk->m_data);
		}
	}
}

static void CheckShader(const SlResourceChunk* file, const SlResourceChunk* chunk, const char* where)
{
	const SlShader& s = *reinterpret_cast<const SlShader*>(chunk->m_data);
	CHECK(s.m_nameHash == Word(file, 0) && strcmp(s.m_pName, Text(file, 4)) == 0);
	CHECK(s.m_entryCount == Word(file, 0xC) && s.m_vertexProgramCount == Word(file, 0x14) && s.m_pixelProgramCount == Word(file, 0x1C));
	for (unsigned int i = 0; i < s.m_entryCount; ++i)
	{
		const unsigned int at = Word(file, 0x10) + i * 0x10;
		const SlShaderEntry& e = s.m_pEntries[i];
		CHECK(strcmp(e.m_pName, Text(file, at)) == 0 && e.m_nameHash == Word(file, at + 4) && e.m_passCount == Word(file, at + 8));
		for (unsigned int k = 0; k < e.m_passCount; ++k)
		{
			const unsigned int pass = Word(file, at + 0xC) + k * 0x10;
			CHECK(e.m_pPasses[k].m_vertexProgram == Word(file, pass + 8) && e.m_pPasses[k].m_pixelProgram == Word(file, pass + 0xC));
		}
	}
	for (unsigned int kind = 0; kind < 2; ++kind)
	{
		const SlShaderProgram* const programs = kind == 0 ? s.m_pVertexPrograms : s.m_pPixelPrograms;
		for (unsigned int i = 0; i < (kind == 0 ? s.m_vertexProgramCount : s.m_pixelProgramCount); ++i)
		{
			const unsigned int at = Word(file, kind == 0 ? 0x18 : 0x20) + i * 0x24;
			CHECK(programs[i].m_pProgram == &programs[i] && programs[i].m_codeSize == Word(file, at + 8));
			CHECK(reinterpret_cast<size_t>(programs[i].m_pCode) == Word(file, at + 0xC));   // in the second buffer
			CHECK(programs[i].m_constantSlots == Word(file, at + 0x10) && programs[i].m_pVertexShader == 0);
		}
	}
}

static void CheckDesc(const SlResourceChunk* file, const SlResourceChunk* chunk, const char* where)
{
	const SlConstantBufferDescChunk& d = *reinterpret_cast<const SlConstantBufferDescChunk*>(chunk->m_data);
	CHECK(strcmp(d.m_pName, Text(file, 4)) == 0 && d.m_descCount == (Word(file, 0xC) >> 8 & 0xFF));
	CHECK(d.m_pMembers == d.m_descs[0].m_pMembers);
	for (unsigned int i = 0; i < d.m_descCount; ++i)
	{
		const unsigned int at = 0x20 + i * 0x20;
		const SlConstantBufferDesc& b = d.m_descs[i];
		CHECK(strcmp(b.m_pNames, Text(file, at + 4)) == 0 && b.m_count == (Word(file, at + 0x10) & 0xFFFF) && b.m_dataSize == Word(file, at + 0x10) >> 16);
		for (unsigned int k = 0; k < b.m_count; ++k)
		{
			const unsigned int member = Word(file, at) + k * 0x20;
			const SlShaderConstantDesc& c = b.m_pMembers[k];
			CHECK(memcmp(&c.m_nameOffset, reinterpret_cast<const char*>(file->m_data) + member + 4, 0x1C) == 0 && c.m_nameHash == b.m_pNameHashes[k]);
			CHECK((c.m_pStructDesc == 0) == (Word(file, member) == 0));
			CHECK(c.m_pStructDesc == 0 || c.m_pStructDesc == &d.m_descs[(Word(file, member) - 0x20) / 0x20]);
		}
		CHECK(memcmp(b.m_pNameHashes, Text(file, at + 0xC), b.m_count * 4) == 0);
		CHECK(b.m_pRegisters->m_count == Word(file, Word(file, at + 8)));
	}
}

static void CheckMaterial(const SlResourceChunk* file, const SlResourceChunk* chunk, const char* where)
{
	const SlMaterial2& m = *reinterpret_cast<const SlMaterial2*>(chunk->m_data);
	CHECK(m.m_nameHash == Word(file, 0) && strcmp(m.m_pName, Text(file, 4)) == 0);
	CHECK(reinterpret_cast<size_t>(m.m_shader.Get()) == Word(file, 0xC) && m.m_platform.m_pMaterial == &m);
	CHECK(m.m_stateCount == Word(file, 0x14) && memcmp(m.m_pStates, Text(file, 0x18), m.m_stateCount * sizeof(SlRenderState)) == 0);
	CHECK(m.m_ppPassStates[0] >= m.m_pStates && m.m_ppPassStates[0] < m.m_pStates + m.m_stateCount);
	CHECK(reinterpret_cast<size_t>(m.m_pStates) % 4 == 0 && m.m_stageMask == Word(file, 0x28));
	for (unsigned int i = 0; i < m.m_samplerCount; ++i)
	{
		const unsigned int at = Word(file, 0x24) + i * 0x28;
		const SlSampler& s = m.m_pSamplerArray[i];
		CHECK(s.m_pOwner == &s && strcmp(s.m_pName, Text(file, at + 4)) == 0 && s.m_stage == Word(file, at + 0x10));
		CHECK(s.m_state.m_values[0] == Word(file, at + 0x14) && reinterpret_cast<size_t>(s.m_texture.Get()) == Word(file, at + 0xC));
	}
	for (unsigned int i = 0; i < m.m_bufferCount; ++i)
	{
		const unsigned int at = Word(file, 0x50) + i * 0x30;
		const SlConstantBuffer& b = m.m_pBuffers[i];
		CHECK(b.m_platform.m_pBuffer == &b && strcmp(b.m_pName, Text(file, at + 4)) == 0 && b.m_size == Word(file, at + 0x18));
		CHECK((b.m_pData == 0) == (Word(file, at + 0x20) == 0));   // none: filled each frame
		CHECK((b.m_pData == 0 || memcmp(b.m_pData, Text(file, at + 0x20), b.m_size) == 0) && reinterpret_cast<size_t>(b.m_pData) % 16 == 0);
		CHECK(reinterpret_cast<size_t>(b.m_desc.m_chunk.Get()) == Word(file, at + 0xC));
		CHECK(reinterpret_cast<size_t>(b.m_desc.m_pDesc) ==
			offsetof(SlConstantBufferDescChunk, m_descs) + (Word(file, at + 0x10) - 0x20) / 0x20 * sizeof(SlConstantBufferDesc));
	}
	for (unsigned int i = 0; i < 8; ++i)
	{
		CHECK((m.m_samplers[i] != 0) == (Word(file, 0x2C + i * 4) != 0) && (m.m_pConstantBuffers[i] != 0) == (Word(file, 0x54 + i * 4) != 0));
	}
}

static void CheckTexture(const SlResourceChunk* file, const SlResourceChunk* chunk, const char* where)
{
	const SlTexture& t = *reinterpret_cast<const SlTexture*>(chunk->m_data);
	CHECK(t.m_nameHash == Word(file, 0) && strcmp(t.m_pName, Text(file, 4)) == 0);
	CHECK(t.m_width == Word(file, 0xC) && t.m_height == Word(file, 0x10) && t.m_depth == Word(file, 0x14) && t.m_format == Word(file, 0x18));
	CHECK(t.m_platform.m_pOwner == &t && t.m_platform.m_pTexture == 0 && t.m_platform.m_imageSize == Word(file, 0x3C));
	CHECK(reinterpret_cast<size_t>(t.m_platform.m_pImage) == Word(file, 0x40));   // in the second buffer
}

static void CheckBlock(const char* where, unsigned char* data, unsigned int size)
{
	const std::vector<unsigned char> before(data, data + size);
	unsigned int newSize = 0;
	DataConvert::Failure failure = {};
	void* const block = DataConvert::ConvertResources(data, size, &newSize, &failure);
	CHECK(block != 0 && failure.m_error == DataConvert::kError_None);
	if (block == 0 || failure.m_error != DataConvert::kError_None)
	{
		printf("  %s, chunk %x, type %x, offset %x\n", DataConvert::GetErrorText(failure.m_error), failure.m_chunk, failure.m_type, failure.m_offset);
		return;
	}
	CHECK(memcmp(&before[0], data, size) == 0);
	if (sizeof(void*) == 4)
	{
		CHECK(newSize == size && memcmp(block, data, size) == 0);
	}
	const Chunks files = Walk(data, size);
	const Chunks chunks = Walk(block, newSize);
	CHECK(files.size() == chunks.size());
	for (size_t i = 0; i < files.size() && i < chunks.size(); ++i)
	{
		CHECK(files[i]->m_type == chunks[i]->m_type && files[i]->m_secondOffset == chunks[i]->m_secondOffset);
		Relocate(chunks[i]);
		switch (files[i]->m_type)
		{
		case 0xE9B7A77: CheckShader(files[i], chunks[i], where); break;
		case 0xE905CF4: CheckDesc(files[i], chunks[i], where); break;
		case 0x109C979: CheckMaterial(files[i], chunks[i], where); break;
		case 0xC82D1D6: CheckTexture(files[i], chunks[i], where); break;
		default: CHECK(!"a known type");
		}
	}
	DataConvert::FreeBlock(block);

	// damaged blocks are refused or converted, never read outside (each word in turn made large)
	for (unsigned int at = 0; at + 4 <= size; at += 4)
	{
		std::vector<unsigned char> bad(before);
		const unsigned int value = 0x7FFFFFF0;
		memcpy(&bad[at], &value, 4);
		void* const result = DataConvert::ConvertResources(&bad[0], size, &newSize, &failure);
		CHECK(result != 0 || failure.m_error != DataConvert::kError_None);
		DataConvert::FreeBlock(result);
	}
}

int main(int argc, char** argv)
{
	unsigned int count;
	const DataConvert::SetupPointerTable* const* layouts = DataConvert::GetAllLayouts(&count);
	CheckLayouts(layouts, count);
	layouts = DataConvert::GetSumoToolLayouts(&count);
	CheckLayouts(layouts, count);
	layouts = DataConvert::GetNavigationLayouts(&count);
	CheckLayouts(layouts, count);
	CheckBuiltInFiles();
	CheckBlock("simple", simple_material_cpu_data, simple_material_cpu_size);
	CheckBlock("simpletex", simpletex_material_cpu_data, simpletex_material_cpu_size);
	CheckBlock("clearfp", clearfp_material_cpu_data, clearfp_material_cpu_size);
	CheckBlock("simpletex2x", simpletex2x_material_cpu_data, simpletex2x_material_cpu_size);
	CheckBlock("missingtexture", g_missingTexture, sizeof(g_missingTexture));
	for (int i = 1; i < argc; ++i)   // more blocks, a file each, or files of the other kinds, or a list of names (@file)
	{
		if (CheckFile(argv[i]))
		{
			continue;
		}
		FILE* const file = fopen(argv[i], "rb");
		std::vector<unsigned char> data(1 << 24);
		data.resize(file != 0 ? fread(&data[0], 1, data.size(), file) : 0);
		Check(!data.empty(), "read", argv[i]);
		if (!data.empty())
		{
			CheckBlock(argv[i], &data[0], static_cast<unsigned int>(data.size()));
			fclose(file);
		}
	}
	PrintNotes();
	printf("data conversion, %d-bit: %d checks, %d failed\n", static_cast<int>(sizeof(void*) * 8), g_checks, g_failed);
	return g_failed != 0;
}
