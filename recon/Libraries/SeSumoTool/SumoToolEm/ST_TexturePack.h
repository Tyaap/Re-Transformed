#pragma once
// A texture pack, the 'PTEX' chunk of a SumoTool file (ST_EmTextureManager::RegisterTexturePack): its textures' DDS files
// ("packages") and the named rectangles on them. Guessed: the names of the members.
namespace Siff
{
	namespace EMTexture
	{
		struct Texture
		{
			const unsigned char* m_pDds;
			unsigned int m_ddsSize;
		};

		struct TextureEntry
		{
			unsigned int m_hash;
			float m_uv[8];
			unsigned int m_package;
		};

		struct TexturePack
		{
			unsigned int m_numTextures;
			unsigned int m_numPackages;
			const Texture* m_pPackages;
			TextureEntry m_textures[1]; // m_numTextures of them
		};
	}
}
