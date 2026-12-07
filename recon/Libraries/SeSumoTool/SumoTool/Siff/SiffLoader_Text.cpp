// Text chunks (text packs) are registered with the load set's text manager by Link and taken out
// again by Unlink. Both do nothing without a load set.
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "TextLoader.h"

void TextLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet == 0)
	{
		return;
	}

	static_cast<SiffLoadSet*>(loadSet)->m_texts.RegisterTextPack(reinterpret_cast<Siff::Text::Header*>(data), name);
}

void TextLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	if (loadSet == 0)
	{
		return;
	}

	static_cast<SiffLoadSet*>(loadSet)->m_texts.UnregisterTextPack(reinterpret_cast<Siff::Text::Header*>(data));
}
