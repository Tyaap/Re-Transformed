// The navigation loader's chunk handlers, keyed by the chunk's four character code ('TRAK' for NavigationDataLoader).
#include "KSiffLoader.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "NavFileHandle.h"
#include "SiffRelocation.h"
#include <map>

template class std::_Tree<std::_Tmap_traits<unsigned int, KSiffChunkHandler*, std::less<unsigned int>, std::allocator<std::pair<const unsigned int, KSiffChunkHandler*> >, false> >;
template class std::map<unsigned int, KSiffChunkHandler*>;

namespace
{
	// A navigation file: pairs of a chunk and the chunk with its relocations, each starting with
	// its total size.
	struct KSiffChunk
	{
		unsigned int m_id; // +0x00 the four character code
		unsigned int m_size; // +0x04 to the next chunk
		unsigned int m_dataSize; // +0x08
		unsigned int m_unknownC; // +0x0C
		union
		{
			char m_data[1]; // +0x10
			struct
			{
				unsigned int m_dataId; // +0x10 the id of the data chunk the relocations belong to
				Siff::Relocation::Entry m_relocations[1]; // +0x14
			};
		};

		KSiffChunk* Next() const
		{
			return reinterpret_cast<KSiffChunk*>(reinterpret_cast<char*>(const_cast<KSiffChunk*>(this)) + m_size);
		}
	};
	static_assert(offsetof(KSiffChunk, m_data) == 0x10 && offsetof(KSiffChunk, m_relocations) == 0x14, "navigation file chunk");
}

std::map<unsigned int, KSiffChunkHandler*> g_KSiffLoader_ChunkHandlers;  // 0x00EEC450

// Each chunk with a handler is relocated and linked.
void __stdcall KSiffLoader_LinkFile(KSiffFileHandle file)
{
	KSiffChunk* chunk = static_cast<KSiffChunk*>(file.m_data);
	KSiffChunk* relocations = chunk->Next();
	while (chunk != reinterpret_cast<KSiffChunk*>(static_cast<char*>(file.m_data) + file.m_size))
	{
		const std::map<unsigned int, KSiffChunkHandler*>::iterator found = g_KSiffLoader_ChunkHandlers.find(chunk->m_id);
		if (found != g_KSiffLoader_ChunkHandlers.end())
		{
			found->second->Relocate(chunk->m_data, relocations->m_relocations);
			found->second->Link(chunk->m_data, chunk->m_dataSize, file.m_pLinkData);
		}
		chunk = relocations->Next();
		relocations = chunk->Next();
	}
}

// Each chunk with a handler is unlinked; every chunk is walked, relocation chunks included.
void __stdcall KSiffLoader_UnlinkFile(KSiffFileHandle file)
{
	for (KSiffChunk* chunk = static_cast<KSiffChunk*>(file.m_data); chunk != reinterpret_cast<KSiffChunk*>(static_cast<char*>(file.m_data) + file.m_size); chunk = chunk->Next())
	{
		const std::map<unsigned int, KSiffChunkHandler*>::iterator found = g_KSiffLoader_ChunkHandlers.find(chunk->m_id);
		if (found != g_KSiffLoader_ChunkHandlers.end())
		{
			found->second->Unlink(chunk->m_data, chunk->m_dataSize);
		}
	}
}
