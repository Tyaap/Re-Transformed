#pragma once
#include "ST_EmTexture.h"
#include "vector"

class ST_EmTextureManager
{
public:
    ST_EmTextureManager() : m_unknown10(0), m_pTextureData(0) {}
    ~ST_EmTextureManager();  // 0x004A0D70
    void RegisterTexturePack(char*);  // 0x004A0F70
    void UnregisterTexturePack(char*);  // 0x004A13B0
    ST_EmTextureEntry * GetTexture(unsigned int) const;  // 0x004A1730 [callgraph2]

    ::t2DSysMap<ST_EmTextureEntry *> m_textures; // +0x0
    unsigned int m_unknown10; // +0x10
    std::vector<ST_EmTexture *> m_packages; // +0x14
    unsigned char * m_pTextureData; // +0x24
};

class CustomTextureManager
{
public:
    virtual ~CustomTextureManager(); // 0x004A0BD0
    virtual void RegisterTexturePack(char*, bool, const char*); // 0x004A0C80
    virtual void UnregisterTexturePack(char*); // 0x004A0CA0
    virtual void SetTexture(unsigned int); // 0x0068CB30
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual ST_EmTextureEntry * GetTexture(unsigned int) const; // 0x004A0CC0
    virtual ST_EmTextureEntry * GetTexture(unsigned int, float&, float&, float&, float&, int&, int&) const; // 0x004A0CF0
    virtual void UnregisterTextureData(const char*); // 0x0068CB30
    virtual void RegisterTextureData(unsigned char*, const char*, unsigned int); // 0x004A0D60

    CustomTextureManager();  // 0x004A0B70

    // CustomTextureManager();  // 0x004A0B70
    // ~CustomTextureManager();  // 0x004A0C40

    ST_EmTextureManager * m_pTextureManager; // +0x4
};
