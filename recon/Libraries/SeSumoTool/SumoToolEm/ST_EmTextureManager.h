#pragma once
#include "ST_EmTexture.h"
#include "vector"

class ST_EmTextureManager
{
public:
	ST_EmTextureManager() : m_unknown10(0), m_pTextureData(0) {}
	~ST_EmTextureManager();  // 0x004A0D70
	void RegisterTexturePack(char* data);  // 0x004A0F70
	void UnregisterTexturePack(char* data);  // 0x004A13B0
	ST_EmTextureEntry* GetTexture(unsigned int hash) const;  // 0x004A1730

	t2DSysMap<ST_EmTextureEntry*> m_textures; // +0x0
	unsigned int m_unknown10; // +0x10
	std::vector<ST_EmTexture*> m_packages; // +0x14
	unsigned char* m_pTextureData; // +0x24
};

class CustomTextureManager
{
public:
	virtual ~CustomTextureManager(); // 0x004A0BD0
	virtual void RegisterTexturePack(char* pack, bool resident, const char* path); // 0x004A0C80
	virtual void UnregisterTexturePack(char* pack); // 0x004A0CA0
	virtual void SetTexture(unsigned int); // 0x0068CB30
	virtual ST_EmTextureEntry* GetTexture(unsigned int id) const; // 0x004A0CC0
	virtual ST_EmTextureEntry* GetTexture(unsigned int hash, float& u0, float& v0, float& u1, float& v1, int& width, int& height) const; // 0x004A0CF0
	virtual void UnregisterTextureData(const char*); // 0x0068CB30
	virtual void RegisterTextureData(unsigned char* data, const char*, unsigned int); // 0x004A0D60

	CustomTextureManager();  // 0x004A0B70

	ST_EmTextureManager* m_pTextureManager; // +0x4
};
