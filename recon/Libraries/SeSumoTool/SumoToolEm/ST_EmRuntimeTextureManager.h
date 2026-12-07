#pragma once
// Hand-written. The tool manager's runtime textures (EmSumoToolManager +0xD0: made by its OnOpen, closed and freed by
// its OnClose): a texture map like the one that starts ST_EmTextureManager, without that class' packages.
#include "ST_EmTexture.h"

class ST_EmRuntimeTextureManager
{
public:
    ST_EmRuntimeTextureManager() : m_unknown10(0), m_closed(false) {}
    void OnClose() { m_closed = true; }
    ST_EmTextureEntry * GetTexture(unsigned int) const;  // 0x004A1730 (folded with ST_EmTextureManager::GetTexture)

    ::t2DSysMap<ST_EmTextureEntry *> m_textures; // +0x0
    unsigned int m_unknown10; // +0x10
    bool m_closed; // +0x14
    char m_pad15[0x3];
};
