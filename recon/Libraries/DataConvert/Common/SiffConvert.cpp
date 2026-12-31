// Converts the Siff files: the SumoTool files (menus, HUD, texts, fonts), whose relocations are a file of their own, and the
// navigation data. Both are chunks that follow each other, the relocations' chunks in the same order.
#include "ChunkConverter.h"
#include "Libraries/Navigation/Game/Source/SiffRelocation.h"
#include <malloc.h>
#include <string.h>
#include <vector>

namespace
{
	using namespace DataConvert;

	struct SiffChunk
	{
		unsigned int m_id;         // the four character code
		unsigned int m_size;       // to the next chunk
		unsigned int m_dataSize;
		unsigned int m_magic;
		// the data; in a relocations chunk the id of the chunk they are for, then the entries, the last of type 0
	};

	enum
	{
		kMagic = 0x44332211,
		kRelocationsId = 'OLER',
		kHeader = sizeof(SiffChunk),
		kChunkAlign = 16,
		kNavigationVersion = 9,
		kVersionOffset = 4
	};

	bool ReadChunk(const char* data, unsigned int size, unsigned int start, SiffChunk& chunk)
	{
		if (start == size)
		{
			return false;
		}
		if (size - start < kHeader)
		{
			Fail(kError_Damaged, 0);
		}
		memcpy(&chunk, data + start, kHeader);
		if (chunk.m_magic != kMagic)
		{
			return false;
		}
		if (chunk.m_size < kHeader || chunk.m_size > size - start || chunk.m_dataSize > chunk.m_size - kHeader)
		{
			Fail(kError_Damaged, 0);
		}
		return true;
	}

	void AddChunk(std::vector<char>& out, SiffChunk header, const std::vector<unsigned char>& data)
	{
		const size_t start = out.size();
		header.m_dataSize = static_cast<unsigned int>(data.size());
		header.m_size = static_cast<unsigned int>(AlignUp(kHeader + data.size(), kChunkAlign));
		out.resize(start + header.m_size, 0);
		memcpy(&out[start], &header, kHeader);
		if (!data.empty())
		{
			memcpy(&out[start + kHeader], &data[0], data.size());
		}
	}

	void SetFailure(Failure* failure, const Stop& stop, unsigned int chunk, unsigned int type)
	{
		if (failure != 0)
		{
			const Failure at = { stop.m_error, chunk, type, stop.m_offset };
			*failure = at;
		}
	}

	char* NewCopy(const std::vector<char>& data)
	{
		char* const copy = new char[data.size() + 1];
		if (!data.empty())
		{
			memcpy(copy, &data[0], data.size());
		}
		return copy;
	}
}

bool DataConvert::ConvertSumoTool(const char* data, unsigned int size, const char* relocs, unsigned int relocsSize,
	SumoToolFile& converted, Failure* failure)
{
	std::vector<char> out;
	std::vector<char> outRelocs;
	unsigned int start = 0;
	unsigned int type = 0;
	if (failure != 0)
	{
		failure->m_error = kError_None;
	}
	try
	{
		SiffChunk chunk;
		SiffChunk relocChunk;
		for (unsigned int relocStart = 0; ReadChunk(data, size, start, chunk); start += chunk.m_size, relocStart += relocChunk.m_size)
		{
			type = chunk.m_id;
			if (!ReadChunk(relocs, relocsSize, relocStart, relocChunk) || relocChunk.m_id != kRelocationsId || relocChunk.m_size < kHeader + 4)
			{
				Fail(kError_Damaged, 0);
			}
			const Siff::Relocation::Entry* const entries = reinterpret_cast<const Siff::Relocation::Entry*>(relocs + relocStart + kHeader + 4);
			const unsigned int most = (relocChunk.m_size - kHeader - 4) / sizeof(Siff::Relocation::Entry);
			std::vector<SlResourceReloc> list;
			for (unsigned int i = 0;; ++i)
			{
				if (i == most)
				{
					Fail(kError_Damaged, 0);
				}
				if (entries[i].m_type == 0)
				{
					break;
				}
				SlResourceReloc reloc;
				reloc.m_flags = kReloc_Offset;
				reloc.m_offset = entries[i].m_offset;
				list.push_back(reloc);
			}
			const unsigned char* const chunkData = reinterpret_cast<const unsigned char*>(data + start + kHeader);
			ChunkConverter converter(chunkData, chunk.m_dataSize, list.empty() ? 0 : &list[0], static_cast<unsigned int>(list.size()));
			try
			{
				const SetupPointerTable* const layout = FindSumoToolLayout(chunk.m_id);
				if (layout != 0)
				{
					converter.Convert(*layout);
				}
				else if (list.empty())
				{
					converter.m_newData.assign(chunkData, chunkData + chunk.m_dataSize);
				}
				else
				{
					Fail(kError_UnknownType, 0);
				}
			}
			catch (const Stop& stop)
			{
				SetFailure(failure, stop, start, type);
				continue;
			}
			AddChunk(out, chunk, converter.m_newData);

			// the relocations keep their number, so that chunk keeps its size
			const size_t newStart = outRelocs.size();
			outRelocs.insert(outRelocs.end(), relocs + relocStart, relocs + relocStart + relocChunk.m_size);
			Siff::Relocation::Entry* const newEntries = reinterpret_cast<Siff::Relocation::Entry*>(&outRelocs[newStart + kHeader + 4]);
			for (size_t i = 0; i < converter.m_newRelocs.size(); ++i)
			{
				newEntries[i].m_offset = static_cast<int>(converter.m_newRelocs[i].m_offset);
			}
		}
	}
	catch (const Stop& stop)
	{
		SetFailure(failure, stop, start, type);
		return false;
	}
	converted.m_pData = NewCopy(out);
	converted.m_size = static_cast<unsigned int>(out.size());
	converted.m_pRelocs = NewCopy(outRelocs);
	converted.m_relocsSize = static_cast<unsigned int>(outRelocs.size());
	return true;
}

void* DataConvert::ConvertNavigation(const void* data, unsigned int size, unsigned int* newSize, Failure* failure)
{
	const char* const bytes = static_cast<const char*>(data);
	std::vector<char> out;
	unsigned int start = 0;
	unsigned int type = 0;
	try
	{
		for (SiffChunk chunk; ReadChunk(bytes, size, start, chunk); start += chunk.m_size)
		{
			type = chunk.m_id;
			if (chunk.m_id == kRelocationsId)
			{
				// always empty
				out.insert(out.end(), bytes + start, bytes + start + chunk.m_size);
				continue;
			}
			unsigned int version = 0;
			if (chunk.m_dataSize >= kVersionOffset + sizeof(version))
			{
				memcpy(&version, bytes + start + kHeader + kVersionOffset, sizeof(version));
			}
			if (chunk.m_id != 'KART' || version != kNavigationVersion)
			{
				Fail(kError_UnknownType, kVersionOffset);
			}
			ChunkConverter converter(reinterpret_cast<const unsigned char*>(bytes + start + kHeader), chunk.m_dataSize, 0, 0, true);
			converter.Convert(*GetNavigationLayout());
			AddChunk(out, chunk, converter.m_newData);
		}
	}
	catch (const Stop& stop)
	{
		SetFailure(failure, stop, start, type);
		return 0;
	}
	void* const block = _aligned_malloc(out.size() + 1, kChunkAlign);
	if (block != 0 && !out.empty())
	{
		memcpy(block, &out[0], out.size());
	}
	*newSize = static_cast<unsigned int>(out.size());
	return block;
}
