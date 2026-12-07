// Hands a key frame chunk to the key frame manager of the load set (the 4th argument): the
// chunk's entry count and the address of the entries that follow it.
#include "KeyFrameLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"

void KeyFrameLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet != 0)
	{
		CKeyFrameChunk* const chunk = reinterpret_cast<CKeyFrameChunk*>(data);
		KeyFrameManager& keyFrames = static_cast<SiffLoadSet*>(loadSet)->m_keyFrames;
		keyFrames.m_pEntries = chunk->m_entries;
		keyFrames.m_count = chunk->m_count;
	}
}

void KeyFrameLoader::Unlink(char*, unsigned int, void*) const
{
}
