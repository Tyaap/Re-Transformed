// The SumoTool texture manager keeps the textures of the registered texture packs: the packages
// (one engine texture made from each DDS file of a pack, m_packages) and the named rectangles on
// them (m_textures, by name hash). A pack holds its texture count, its package count, the package
// records (8 bytes each, the DDS file first) and the texture records (0x28 bytes each: the name hash,
// the corners' UVs and the package's index in the pack).
// Registering makes the packages (a set keyed by DDS file, sized for the pack, notes the ones
// seen) and the textures not known yet; unregistering releases the pack's packages (by DDS file)
// and textures. A texture's half-texel inset UVs are worked out from its package's size.
// CustomTextureManager owns a texture manager and asks the SumoTool manager's for textures it does
// not have.
// RegisterTexturePack and UnregisterTexturePack are among the functions written as ordinary members.
// The DDS file's pixel format picks the texture format: DXT1 4, DXT3 5, DXT5 6, DXT2 / DXT4 and others 1
// (32-bit RGBA when 0x20 bits per pixel); the DXT formats are compressed. The names of the unnamed
// functions and of PackageSet are descriptive.

#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ST_EmTextureManager.h"
#include "ST_EmRuntimeTextureManager.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlRender/Common/SlTexture.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include <string.h>
#include "SlSceneManager/PcDx9/SlTextureFormat.h"

// a texture pack's records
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
	}
}

namespace
{
	// a .dds file's start: the "DDS " magic, then the DirectDraw surface header
	struct DdsFile
	{
		unsigned int m_magic;
		unsigned int m_size;            // 124
		unsigned int m_flags;
		unsigned int m_height;          // +0x0C
		unsigned int m_width;           // +0x10
		unsigned int m_pitchOrLinearSize;
		unsigned int m_depth;
		unsigned int m_mipMapCount;
		unsigned int m_unknown1[11];
		struct PixelFormat
		{
			unsigned int m_size;        // 32
			unsigned int m_flags;
			unsigned int m_fourCC;      // +0x54 in the file
			unsigned int m_rgbBitCount; // +0x58
			unsigned int m_rBitMask;
			unsigned int m_gBitMask;
			unsigned int m_bBitMask;
			unsigned int m_aBitMask;
		} m_pixelFormat;
		unsigned int m_caps[4];
		unsigned int m_unknown2;
	};
	static_assert(sizeof(DdsFile) == 0x80, "DDS file header");
	// Guessed: the names.
	enum
	{
		kFourCC_DXT1 = 0x31545844,
		kFourCC_DXT2 = 0x32545844,
		kFourCC_DXT3 = 0x33545844,
		kFourCC_DXT4 = 0x34545844,
		kFourCC_DXT5 = 0x35545844
	};

	struct TexturePack
	{
		unsigned int m_numTextures;
		unsigned int m_numPackages;
		const Siff::EMTexture::Texture* m_pPackages;
		Siff::EMTexture::TextureEntry m_textures[1];
	};
}

// a set of packages keyed by their DDS file: chained buckets (indices, -1 for none)
struct PackageSet
{
	void Init(unsigned int capacity);                                       // 0x004A0A10
	~PackageSet();                                                          // 0x004A09A0

	bool Contains(const unsigned char* dds) const
	{
		if (m_pBuckets != 0)
		{
			unsigned int key = reinterpret_cast<unsigned int>(dds);
			key += ~(key << 15);
			key = (key >> 10 ^ key) * 9;
			key ^= key >> 6;
			key += ~(key << 11);
			for (int i = m_pBuckets[(key ^ key >> 16) & m_mask]; i != -1; i = m_pNext[i])
			{
				if (m_pItems[i]->m_pData == dds)
				{
					return m_pItems[i] != 0;
				}
			}
		}
		return false;
	}

	void Add(ST_EmTexture* package)
	{
		unsigned int key = reinterpret_cast<unsigned int>(package->m_pData);
		key += ~(key << 15);
		key = (key >> 10 ^ key) * 9;
		key ^= key >> 6;
		key += ~(key << 11);
		const unsigned int bucket = (key ^ key >> 16) & m_mask;
		m_pNext[m_count] = m_pBuckets[bucket];
		m_pBuckets[bucket] = static_cast<int>(m_count);
		m_pItems[m_count] = package;
		++m_count;
	}

	int* m_pBuckets;                        // +0x00
	int* m_pNext;                           // +0x04
	unsigned int m_mask;                    // +0x08
	unsigned int m_capacity;                // +0x0C
	unsigned int m_count;                   // +0x10
	ST_EmTexture** m_pItems;       // +0x14
};

PackageSet::~PackageSet()
{
	delete[] m_pBuckets;
	delete[] m_pNext;
	delete[] m_pItems;
}

void PackageSet::Init(unsigned int capacity)
{
	delete[] m_pBuckets;
	delete[] m_pNext;
	delete[] m_pItems;
	m_pBuckets = 0;
	m_pNext = 0;
	m_pItems = 0;
	m_count = 0;
	m_capacity = capacity;
	if (capacity != 0)
	{
		m_pBuckets = new int[capacity];
		m_pNext = new int[capacity];
		m_pItems = new ST_EmTexture * [capacity];
		m_mask = capacity - 1;
		for (unsigned int i = 0; i < m_capacity; ++i)
		{
			m_pBuckets[i] = -1;
		}
	}
}

// the sorted map

template <class T>
int t2DSysMap<T>::BinarySearch(unsigned int key) const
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
				return middle;
			}
		}
	}
	return -1;
}

template <class T>
void t2DSysMap<T>::Grow()
{
	if (m_pData == 0)
	{
		m_capacity = m_growStep;
		m_pData = static_cast<Entry*>(SumoToolGlobalMalloc(m_growStep * sizeof(Entry), 4, 0, 0));
		memset(m_pData, 0, m_capacity * sizeof(Entry));
		return;
	}
	Entry* const data = static_cast<Entry*>(SumoToolGlobalMalloc((m_growStep + m_capacity) * sizeof(Entry), 4, 0, 0));
	if (m_pData != 0)
	{
		memcpy(data, m_pData, m_capacity * sizeof(Entry));
		SumoToolGlobalFree(m_pData, 0);
	}
	m_capacity += m_growStep;
	m_pData = data;
}

template <class T>
void t2DSysMap<T>::ReAlloc()
{
	if (m_capacity != 0 && m_count != 0)
	{
		m_capacity -= m_growStep;
		Entry* const data = static_cast<Entry*>(SumoToolGlobalMalloc(m_capacity - m_growStep, 4, 0, 0));
		if (m_pData != 0)
		{
			memcpy(data, m_pData, m_capacity * sizeof(Entry));
			SumoToolGlobalFree(m_pData, 0);
		}
		m_pData = data;
		return;
	}
	SumoToolGlobalFree(m_pData, 0);
	m_pData = 0;
}

template <class T>
bool t2DSysMap<T>::Insert(unsigned int key, const T& value)
{
	if (BinarySearch(key) != -1)
	{
		return false;
	}
	if (m_capacity - 1 < m_count || m_capacity == 0)
	{
		Grow();
	}
	unsigned int at = m_count;
	if (at == 0)
	{
		m_pData[0].m_key = key;
		m_pData[0].m_value = value;
		++m_count;
		return true;
	}
	for (; at != 0 && key < m_pData[at - 1].m_key; --at)
	{
		m_pData[at] = m_pData[at - 1];
	}
	m_pData[at].m_key = key;
	m_pData[at].m_value = value;
	++m_count;
	return true;
}

template <class T>
bool t2DSysMap<T>::Erase(unsigned int key)
{
	if (m_count != 0)
	{
		unsigned int at = static_cast<unsigned int>(BinarySearch(key));
		if (at != 0xFFFFFFFF)
		{
			for (; at < m_count - 1; ++at)
			{
				m_pData[at] = m_pData[at + 1];
			}
			--m_count;
			if (m_count < m_capacity - m_growStep)
			{
				ReAlloc();
			}
			for (unsigned int i = m_count; i < m_capacity; ++i)
			{
				m_pData[i].m_key = 0;
				m_pData[i].m_value = 0;
			}
			if (m_count == 0)
			{
				SumoToolGlobalFree(m_pData, 0);
				m_pData = 0;
				m_capacity = 0;
			}
			return true;
		}
	}
	return false;
}

// the storage goes with the map
template <class T>
t2DSysMap<T>::~t2DSysMap()
{
	if (m_pData != 0)
	{
		SumoToolGlobalFree(m_pData, 0);
	}
}

template class t2DSysMap<ST_EmTextureEntry*>;

// makes the package's engine texture from its DDS file: the size and pixel format of the header,
// the pixels after it
void MakePackageTexture(ST_EmTexture* package, const Siff::EMTexture::Texture& record)
{
	const unsigned char* const dds = record.m_pDds;
	const DdsFile& header = *reinterpret_cast<const DdsFile*>(dds);
	const unsigned char* pixels = dds + sizeof(DdsFile);
	SlTextureCreationParams params;
	params.m_usage = 0;
	params.m_pool = 1;
	params.m_format = SlTextureFormat_A8R8G8B8;
	params.m_ownsSurface = 0;
	params.m_compressed = 0;
	params.m_creationFlags = 0;
	package->m_pData = dds;
	const unsigned int fourCC = header.m_pixelFormat.m_fourCC;
	switch (fourCC)
	{
	case kFourCC_DXT1:
		params.m_format = SlTextureFormat_DXT1;
		params.m_compressed = 1;
		break;
	case kFourCC_DXT3:
		params.m_format = SlTextureFormat_DXT3;
		params.m_compressed = 1;
		break;
	case kFourCC_DXT5:
		params.m_format = SlTextureFormat_DXT5;
		params.m_compressed = 1;
		break;
	case kFourCC_DXT2:
	case kFourCC_DXT4:
		break;
	default:
		if (header.m_pixelFormat.m_rgbBitCount == 0x20)
		{
			params.m_format = SlTextureFormat_A8R8G8B8;
			params.m_compressed = 0;
		}
		break;
	}
	params.m_width = header.m_width;
	params.m_height = header.m_height;
	package->m_height = params.m_height;
	params.m_depth = 1;
	params.m_renderTarget = 0;
	package->m_width = params.m_width;
	params.m_cubeMap = 0;
	params.m_arraySize = 1;
	package->m_texture = SeTextureManager::ms_pSE_RTTI_SINGLETON->CreateRuntimeTexture(params, const_cast<unsigned char**>(&pixels), 4);
}

// a texture takes its package's size and works out its UVs pulled in by half a texel
void SetEntryPackage(ST_EmTextureEntry* entry, ST_EmTexture* package)
{
	entry->m_insetSet = false;
	entry->m_pPackage = package;
	entry->m_width = package->m_width;
	entry->m_height = package->m_height;
	const float halfU = (1.0f / static_cast<float>(entry->m_width)) * 0.5f;
	const float halfV = (1.0f / static_cast<float>(entry->m_height)) * 0.5f;
	entry->m_insetUv[0] = halfU + entry->m_uv[0];
	entry->m_insetUv[1] = halfV + entry->m_uv[1];
	entry->m_insetUv[2] = entry->m_uv[2] - halfU;
	entry->m_insetUv[3] = entry->m_uv[3] + halfV;
	entry->m_insetUv[4] = entry->m_uv[4] - halfU;
	entry->m_insetUv[5] = entry->m_uv[5] - halfV;
	entry->m_insetUv[6] = entry->m_uv[6] + halfU;
	entry->m_insetUv[7] = entry->m_uv[7] - halfV;
}

ST_EmTexture::ST_EmTexture(const Siff::EMTexture::Texture* record) : m_width(0), m_height(0), m_pData(0)
{
	MakePackageTexture(this, *record);
}

ST_EmTexture::~ST_EmTexture()
{
	SeNodeRelease::Release(m_texture);
}

ST_EmTextureEntry::ST_EmTextureEntry(const Siff::EMTexture::TextureEntry* record)
	: m_pPackage(0), m_hash(0), m_loadState(0), m_refCount(0)
{
	for (int k = 0; k < 8; ++k)
	{
		m_uv[k] = 0.0f;
		m_insetUv[k] = 0.0f;
	}
	m_hash = record->m_hash;
	for (int k = 0; k < 8; ++k)
	{
		m_uv[k] = record->m_uv[k];
	}
}

ST_EmTextureEntry::~ST_EmTextureEntry()
{
	m_pPackage = 0;
}

ST_EmTextureManager::~ST_EmTextureManager()
{
	for (unsigned int i = 0; i < m_textures.m_count; ++i)
	{
		delete m_textures.m_pData[i].m_value;
	}
	if (m_textures.m_pData != 0)
	{
		SumoToolGlobalFree(m_textures.m_pData, 0);
		m_textures.m_pData = 0;
	}
	m_textures.m_count = 0;
	m_textures.m_capacity = 0;
	for (std::vector<ST_EmTexture*>::iterator it = m_packages.begin(); it != m_packages.end(); ++it)
	{
		delete* it;
		*it = 0;
	}
	m_packages.clear();
}

void ST_EmTextureManager::RegisterTexturePack(char* data)
{
	const TexturePack* const pack = reinterpret_cast<const TexturePack*>(data);
	const Siff::EMTexture::Texture* record = pack->m_pPackages;
	const Siff::EMTexture::TextureEntry* texture = pack->m_textures;
	PackageSet seen = { 0, 0, 0, 0, 0, 0 };
	seen.Init(pack->m_numPackages);
	const unsigned int firstPackage = static_cast<unsigned int>(m_packages.size());
	for (unsigned int i = 0; i < pack->m_numPackages; ++i, ++record)
	{
		ST_EmTexture* const package = new ST_EmTexture(record);
		m_packages.push_back(package);
		if (seen.m_count < seen.m_capacity && !seen.Contains(package->m_pData))
		{
			seen.Add(package);
		}
	}
	for (unsigned int i = 0; i < pack->m_numTextures; ++i, ++texture)
	{
		ST_EmTextureEntry* const entry = new ST_EmTextureEntry(texture);
		SetEntryPackage(entry, m_packages[texture->m_package + firstPackage]);
		const unsigned int hash = entry->m_hash;
		if (GetTexture(hash) == 0)
		{
			m_textures.Insert(hash, entry);
		}
		else
		{
			delete entry;
		}
	}
}

void ST_EmTextureManager::UnregisterTexturePack(char* data)
{
	const TexturePack* const pack = reinterpret_cast<const TexturePack*>(data);
	const Siff::EMTexture::Texture* record = pack->m_pPackages;
	for (unsigned int i = 0; i < pack->m_numPackages; ++i, ++record)
	{
		for (std::vector<ST_EmTexture*>::iterator it = m_packages.begin(); it != m_packages.end(); ++it)
		{
			ST_EmTexture* const package = *it;
			if (record->m_pDds == package->m_pData)
			{
				delete package;
				m_packages.erase(it);
				break;
			}
		}
	}
	const Siff::EMTexture::TextureEntry* texture = pack->m_textures;
	for (unsigned int i = 0; i < pack->m_numTextures; ++i, ++texture)
	{
		ST_EmTextureEntry* const entry = GetTexture(texture->m_hash);
		if (entry != 0)
		{
			delete entry;
			m_textures.Erase(texture->m_hash);
		}
	}
}

ST_EmTextureEntry* ST_EmTextureManager::GetTexture(unsigned int hash) const
{
	return m_textures.Find(hash);
}

// the runtime textures' (the same body: folded with the one above)
ST_EmTextureEntry* ST_EmRuntimeTextureManager::GetTexture(unsigned int hash) const
{
	return m_textures.Find(hash);
}

// the custom texture manager

CustomTextureManager::CustomTextureManager()
{
	m_pTextureManager = new ST_EmTextureManager;
}

CustomTextureManager::~CustomTextureManager()
{
	delete m_pTextureManager;
}

// the texture from the tool's own manager, or else the tool manager's
ST_EmTextureEntry* CustomTextureManager::GetTexture(unsigned int hash, float& u0, float& v0, float& u1, float& v1, int& width, int& height) const
{
	ST_EmTextureEntry* entry = m_pTextureManager->GetTexture(hash);
	if (entry == 0)
	{
		entry = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetTextureManager()->GetTexture(hash);
		if (entry == 0)
		{
			return entry;
		}
	}
	u0 = entry->m_uv[1];
	v0 = entry->m_uv[0];
	u1 = entry->m_uv[5];
	v1 = entry->m_uv[4];
	width = static_cast<int>(entry->m_width);
	height = static_cast<int>(entry->m_height);
	return entry;
}

ST_EmTextureEntry* CustomTextureManager::GetTexture(unsigned int id) const
{
	ST_EmTextureEntry* const entry = m_pTextureManager->GetTexture(id);
	if (entry != 0)
	{
		return entry;
	}
	return EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetTextureManager()->GetTexture(id);
}

void CustomTextureManager::RegisterTexturePack(char* pack, bool resident, const char* path)
{
	m_pTextureManager->RegisterTexturePack(pack);
}

void CustomTextureManager::UnregisterTexturePack(char* pack)
{
	m_pTextureManager->UnregisterTexturePack(pack);
}

void CustomTextureManager::RegisterTextureData(unsigned char* data, const char*, unsigned int)
{
	m_pTextureManager->m_pTextureData = data;
}

void CustomTextureManager::SetTexture(unsigned int)
{
}

void CustomTextureManager::UnregisterTextureData(const char*)
{
}
