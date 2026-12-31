// Converts a resource file's first buffer (its format: SlResourceFile.h) to this build's layouts.
#include "ChunkConverter.h"
#include <map>
#include <malloc.h>
#include <mutex>
#include <string.h>
#include <vector>

namespace
{
	using namespace DataConvert;

	enum
	{
		kBlockAlign = 0x80,        // a chunk's size is a multiple of this
		kFileVersion = 34          // the chunks the game reads (Sl_File_Version)
	};

	// what the resource database has open: the file's block, the converted one
	struct OpenBlock
	{
		void* m_pBlock;
		unsigned int m_size;
	};
	std::mutex g_openMutex;
	std::map<void*, OpenBlock> g_openBlocks;
}

const char* DataConvert::GetErrorText(Error error)
{
	switch (error)
	{
	case kError_None: return "no error";
	case kError_Damaged: return "damaged data";
	case kError_UnknownType: return "no layout for this type";
	case kError_UnknownPointer: return "a relocation where the layout has no pointer";
	case kError_NotRelocated: return "a pointer without a relocation";
	case kError_Overlap: return "two objects share bytes";
	case kError_UnknownTarget: return "an offset into a resource without a layout";
	}
	return "unknown";
}

void* DataConvert::ConvertResources(const void* data, unsigned int size, unsigned int* newSize, Failure* failure)
{
	const unsigned char* const bytes = static_cast<const unsigned char*>(data);
	const unsigned int kHeader = offsetof(SlResourceChunk, m_data);
	const unsigned int kRelocHeader = offsetof(SlResourceChunk, m_relocations);   // with the count
	std::vector<unsigned char> out;
	Failure at = { kError_None, 0, 0, 0 };
	if (failure != 0)
	{
		*failure = at;
	}
	try
	{
		for (unsigned int start = 0; start != size;)
		{
			at.m_chunk = start;
			at.m_type = 0;
			if (size - start < kHeader)
			{
				Fail(kError_Damaged, 0);
			}
			SlResourceChunk chunk;
			memcpy(&chunk, bytes + start, kHeader);
			at.m_type = chunk.m_type;
			if (chunk.m_size < kHeader || chunk.m_size > size - start || chunk.m_dataSize > chunk.m_size - kHeader
				|| size - start - chunk.m_size < kRelocHeader)
			{
				Fail(kError_Damaged, 0);
			}
			SlResourceChunk relocs;
			memcpy(&relocs, bytes + start + chunk.m_size, kRelocHeader);
			if (relocs.m_size < kRelocHeader || relocs.m_size > size - start - chunk.m_size
				|| relocs.m_relocationCount > (relocs.m_size - kRelocHeader) / sizeof(SlResourceReloc))
			{
				Fail(kError_Damaged, 0);
			}
			const unsigned char* const relocBytes = bytes + start + chunk.m_size;
			ChunkConverter converter(bytes + start + kHeader, chunk.m_dataSize,
				reinterpret_cast<const SlResourceReloc*>(relocBytes + kRelocHeader), relocs.m_relocationCount);
			if (chunk.m_version == kFileVersion)
			{
				try
				{
					const SetupPointerTable* const layout = FindResourceLayout(chunk.m_type);
					if (layout == 0)
					{
						Fail(kError_UnknownType, 0);
					}
					converter.Convert(*layout);
				}
				catch (const Stop& stop)
				{
					if (failure != 0 && failure->m_error == kError_None)
					{
						*failure = at;
						failure->m_error = stop.m_error;
						failure->m_offset = stop.m_offset;
					}
					converter.m_newData.clear();
					converter.m_newRelocs.clear();
					chunk.m_type = 0;
				}
			}

			// the chunk, then its relocations: as many as before, so that part keeps its size
			const size_t newStart = out.size();
			const size_t newChunkSize = AlignUp(kHeader + converter.m_newData.size(), kBlockAlign);
			SlResourceChunk header = chunk;
			header.m_size = static_cast<unsigned int>(newChunkSize);
			header.m_dataSize = static_cast<unsigned int>(converter.m_newData.size());
			out.resize(newStart + newChunkSize + relocs.m_size, 0);
			memcpy(&out[newStart], &header, kHeader);
			if (!converter.m_newData.empty())
			{
				memcpy(&out[newStart + kHeader], &converter.m_newData[0], converter.m_newData.size());
			}
			memcpy(&out[newStart + newChunkSize], &relocs, kRelocHeader);
			const unsigned int relocCount = static_cast<unsigned int>(converter.m_newRelocs.size());
			memcpy(&out[newStart + newChunkSize + kHeader], &relocCount, sizeof(relocCount));
			if (!converter.m_newRelocs.empty())
			{
				memcpy(&out[newStart + newChunkSize + kRelocHeader], &converter.m_newRelocs[0], converter.m_newRelocs.size() * sizeof(SlResourceReloc));
			}
			start += chunk.m_size + relocs.m_size;
		}
	}
	catch (const Stop& stop)
	{
		if (failure != 0)
		{
			*failure = at;
			failure->m_error = stop.m_error;
			failure->m_offset = stop.m_offset;
		}
		return 0;
	}
	void* const block = _aligned_malloc(out.empty() ? 1 : out.size(), kBlockAlign);
	if (block != 0 && !out.empty())
	{
		memcpy(block, &out[0], out.size());
	}
	*newSize = static_cast<unsigned int>(out.size());
	return block;
}

void DataConvert::FreeBlock(void* block)
{
	_aligned_free(block);
}

void* DataConvert::OpenResources(void* data, unsigned int& size, Failure* failure)
{
	if (!kNeeded || data == 0)
	{
		return data;
	}
	OpenBlock open;
	open.m_pBlock = ConvertResources(data, size, &open.m_size, failure);
	if (open.m_pBlock == 0)
	{
		return 0;
	}
	ReleaseResources(data);
	const std::lock_guard<std::mutex> lock(g_openMutex);
	g_openBlocks[data] = open;
	size = open.m_size;
	return open.m_pBlock;
}

void* DataConvert::FindResources(void* data, unsigned int& size)
{
	if (!kNeeded || data == 0)
	{
		return data;
	}
	const std::lock_guard<std::mutex> lock(g_openMutex);
	const std::map<void*, OpenBlock>::const_iterator it = g_openBlocks.find(data);
	if (it == g_openBlocks.end())
	{
		return 0;
	}
	size = it->second.m_size;
	return it->second.m_pBlock;
}

void DataConvert::ReleaseResources(void* data)
{
	if (!kNeeded)
	{
		return;
	}
	const std::lock_guard<std::mutex> lock(g_openMutex);
	const std::map<void*, OpenBlock>::iterator it = g_openBlocks.find(data);
	if (it != g_openBlocks.end())
	{
		FreeBlock(it->second.m_pBlock);
		g_openBlocks.erase(it);
	}
}
