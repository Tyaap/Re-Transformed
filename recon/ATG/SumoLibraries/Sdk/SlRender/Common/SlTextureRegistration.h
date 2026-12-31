#pragma once

class SlRenderContext;

class SlTextureRegistration
{
public:
	static unsigned int RegisterTexture(void* data, unsigned int, void*, unsigned int, void* context);  // 0x004482A0
	static void RegisterTexture(SlRenderContext& context, void* data);  // 0x00448300
	static unsigned int UnRegisterTexture(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00448330
	static void UnRegisterTexture(SlRenderContext&, void* data);  // 0x00448370
};
