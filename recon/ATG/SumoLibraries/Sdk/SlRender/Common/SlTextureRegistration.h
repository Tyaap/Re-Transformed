#pragma once

class SlRenderContext;

class SlTextureRegistration
{
public:
    static unsigned int RegisterTexture(void*, unsigned int, void*, unsigned int, void*);  // 0x004482A0
    static void RegisterTexture(SlRenderContext&, void*);  // 0x00448300
    static unsigned int UnRegisterTexture(void*, unsigned int, void*, unsigned int, void*);  // 0x00448330
    static void UnRegisterTexture(SlRenderContext&, void*);  // 0x00448370
};
