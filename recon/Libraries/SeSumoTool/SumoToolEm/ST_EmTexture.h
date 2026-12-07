#pragma once
// Hand-written. The SumoTool texture manager's containers (Libraries/SeSumoTool/SumoToolEm):
// - t2DSysMap<T>: a map from a 32-bit key to a value kept as a sorted array of {key, value}
// pairs (storage from SumoToolGlobalMalloc); it grows by m_growStep and shrinks again when a
// whole step is free;
// - ST_EmTexture: one texture of a texture pack (the DDS file inside the pack, the
// engine texture made from it and its size);
// - ST_EmTextureEntry: a named rectangle of a package (its corners' UVs, the same pulled in by
// half a texel, the package's size).
// Known from ST_EmTextureManager.cpp. Guessed: the names of the members and of the unknown words.
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SePtr.h"

class SeDefinitionTextureNode;

// a texture pack's records (defined in ST_EmTextureManager.cpp): a package's DDS file and a named
// rectangle's hash, corners' UVs and package index
namespace Siff
{
	namespace EMTexture
	{
		struct Texture;
		struct TextureEntry;
	}
}

template <class T>
class t2DSysMap
{
public:
	struct Entry
	{
		unsigned int m_key;
		T m_value;
	};

	// empty, growing by 1024 entries (inlined everywhere)
	t2DSysMap() : m_pData(0), m_count(0), m_capacity(0), m_growStep(0x400)
	{
	}

	~t2DSysMap();                                           // 0x004A15A0 (ST_EmTextureEntry*)

	int BinarySearch(unsigned int key) const;                // 0x004A1890 (ST_EmTextureEntry*)
	bool Insert(unsigned int key, const T& value);          // 0x004A15C0 (ST_EmTextureEntry*)
	bool Erase(unsigned int key);                           // 0x004A1680 (ST_EmTextureEntry*)
	void Grow();                                            // 0x004A1790 (ST_EmTextureEntry*)
	void ReAlloc();                                         // 0x004A1820 (ST_EmTextureEntry*)

	// the value under a key, or 0 (inlined everywhere)
	T Find(unsigned int key) const
	{
		if (m_count != 0)
		{
			int low = 0;
			int high = static_cast<int>(m_count) - 1;
			while (low <= high)
			{
				const int middle = (high - low) / 2 + low;
				const unsigned int found = m_pData[middle].m_key;
				if (found < key)
				{
					low = middle + 1;
				}
				else if (found > key)
				{
					high = middle - 1;
				}
				else
				{
					return middle == -1 ? 0 : m_pData[middle].m_value;
				}
			}
		}
		return 0;
	}

	Entry* m_pData;             // +0x0
	unsigned int m_count;       // +0x4
	unsigned int m_capacity;    // +0x8
	unsigned int m_growStep;    // +0xC
};

class ST_EmTexture
{
public:
	explicit ST_EmTexture(const Siff::EMTexture::Texture* record);    // inlined (the pack's registration)
	~ST_EmTexture();                                                    // inlined: releases the texture

	SePtr<SeDefinitionTextureNode > m_texture;  // +0x00 the engine texture (8 bytes)
	unsigned int m_width;                  // +0x08
	unsigned int m_height;                 // +0x0C
	const unsigned char* m_pData;          // +0x10 the DDS file inside the pack
};

class ST_EmTextureEntry
{
public:
	explicit ST_EmTextureEntry(const Siff::EMTexture::TextureEntry* record);  // inlined: zeroed, then the record's hash and UVs
	~ST_EmTextureEntry();                                                     // inlined: forgets the package

	ST_EmTexture* m_pPackage;       // +0x00
	unsigned int m_hash;                   // +0x04 the texture's name hash (the map key)
	float m_uv[8];                         // +0x08 the four corners' UVs
	float m_insetUv[8];                    // +0x28 the same pulled in by half a texel
	bool m_insetSet;                       // +0x48
	unsigned int m_width;                  // +0x4C the package's size
	unsigned int m_height;                 // +0x50
	unsigned int m_loadState;              // +0x54
	unsigned int m_refCount;               // +0x58
};
