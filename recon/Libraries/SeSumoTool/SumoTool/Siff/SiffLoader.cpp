// The loader keeps one handler per chunk type, keyed by the chunk's four character code, in a global map. Registering
// a type that has a handler already does nothing.
#include "FontLoader.h"
#include "KeyFrameLoader.h"
#include "ObjectLoader.h"
#include "QuickLookupLoader.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_CustomTextureLoader.h"
#include "SceneLoader.h"
#include "SiffChunkHandler.h"
#include "TextLoader.h"
#include "Libraries/Race/Source/SiffLoaderClass.h"
#include "Libraries/Navigation/Game/Source/SiffRelocation.h"
#include "SiffLoader.h"
#include <map>

SiffLoader g_siff_loader;  // 0x00EC1F34

template class std::_Tree<std::_Tmap_traits<unsigned int, SiffChunkHandler*, std::less<unsigned int>, std::allocator<std::pair<const unsigned int, SiffChunkHandler*> >, false> >;
template class std::map<unsigned int, SiffChunkHandler*>;

// SiffLoader_RegisterChunkHandler<T>(id)
template <typename T>
void SiffLoader_RegisterChunkHandler(unsigned int id)
{
	if (g_siff_loader.find(id) == g_siff_loader.end())
	{
		g_siff_loader.insert(std::make_pair(id, static_cast<SiffChunkHandler*>(new T)));
	}
}

template void SiffLoader_RegisterChunkHandler<KeyFrameLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<SceneLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<ObjectLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<FontLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<TextLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<QuickLookupLoader>(unsigned int);
template void SiffLoader_RegisterChunkHandler<ST_CustomTextureLoader>(unsigned int);

namespace
{
	// A file's chunks follow each other until the magic stops.
	struct SiffChunk
	{
		enum
		{
			kMagic = 0x44332211
		};
		unsigned int m_id; // +0x00 the four character code
		unsigned int m_size; // +0x04 to the next chunk
		unsigned int m_dataSize; // +0x08
		unsigned int m_magic; // +0x0C
		union
		{
			char m_data[1]; // +0x10
			struct
			{
				unsigned int m_dataId; // +0x10 the id of the data chunk the relocations belong to
				Siff::Relocation::Entry m_relocations[1]; // +0x14
			};
		};

		SiffChunk* Next() { return reinterpret_cast<SiffChunk*>(reinterpret_cast<char*>(this) + m_size); }
	};
	static_assert(offsetof(SiffChunk, m_data) == 0x10 && offsetof(SiffChunk, m_relocations) == 0x14, "SumoTool file chunk");
}

// a loaded chunk's pointers made absolute: each relocation entry (0 type ends the list) has the
// chunk's base added to the pointer it names
void KSiffChunkHandler::Relocate(char* base, const Siff::Relocation::Entry* entries) const
{
	for (; entries->m_type != 0; entries++)
	{
		size_t* const target = reinterpret_cast<size_t*>(base + entries->m_offset);
		*target = *target + reinterpret_cast<size_t>(base);
	}
}

void SiffLoader::LinkFile(char* data, unsigned int size, char* relocations, unsigned int relocationsSize, bool isAsync, void* file, const char* name)
{
	SiffChunk* relocation = reinterpret_cast<SiffChunk*>(relocations);
	for (SiffChunk* chunk = reinterpret_cast<SiffChunk*>(data); chunk != reinterpret_cast<SiffChunk*>(data + size) && chunk->m_magic == SiffChunk::kMagic;
		chunk = chunk->Next())
	{
		const iterator found = find(chunk->m_id);
		if (found != end())
		{
			found->second->Relocate(chunk->m_data, relocation->m_relocations);
			found->second->Link(chunk->m_data, chunk->m_dataSize, isAsync, file, name);
		}
		relocation = relocation->Next();
	}
}

void SiffLoader::UnlinkFile(char* data, unsigned int size, void* file)
{
	for (SiffChunk* chunk = reinterpret_cast<SiffChunk*>(data); chunk != reinterpret_cast<SiffChunk*>(data + size) && chunk->m_magic == SiffChunk::kMagic;
		chunk = chunk->Next())
	{
		const iterator found = find(chunk->m_id);
		if (found != end())
		{
			found->second->Unlink(chunk->m_data, chunk->m_dataSize, file);
		}
	}
}

// An empty load set. The key frame manager's count stays unset until a pack registers.
SiffLoadSet::SiffLoadSet() : m_flags(0)
{
	m_keyFrames.m_pEntries = 0;
}

// 0x00497B10 folded into KSiffChunkHandler::Relocate on PC (identical code)
void SiffChunkHandler::Relocate(char* base, const Siff::Relocation::Entry* entries) const
{
	for (; entries->m_type != 0; entries++)
	{
		size_t* const target = reinterpret_cast<size_t*>(base + entries->m_offset);
		*target = *target + reinterpret_cast<size_t>(base);
	}
}

SiffChunkHandler::~SiffChunkHandler()
{
}
