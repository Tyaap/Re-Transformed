// Passes a custom texture chunk to the custom texture manager of the load set (the 4th argument):
// Link registers the pack (data, the bool and the name), Unlink unregisters it.
#include "ST_CustomTextureLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"

void ST_CustomTextureLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet != 0)
	{
		static_cast<SiffLoadSet*>(loadSet)->m_textures.RegisterTexturePack(data, flag, name);
	}
}

void ST_CustomTextureLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	if (loadSet != 0)
	{
		static_cast<SiffLoadSet*>(loadSet)->m_textures.UnregisterTexturePack(data);
	}
}
