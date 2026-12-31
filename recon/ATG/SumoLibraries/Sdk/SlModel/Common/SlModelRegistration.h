#pragma once

class SlRenderContext;

class SlModelRegistration
{
public:
	static void Init(SlRenderContext&);  // 0x00426350
	static unsigned int RegisterModel(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00426400
	static void RegisterModel(SlRenderContext& context, void* data);  // 0x00426490
	static unsigned int UnRegisterModel(void* data, unsigned int, void*, unsigned int, void* context);  // 0x004264F0
	static void UnRegisterModel(SlRenderContext&, void* data);  // 0x00426530
	static unsigned int RegisterModelResource(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00426550
	static void RegisterModelResource(SlRenderContext& context, void* data);  // 0x004265C0
	static unsigned int UnRegisterModelResource(void* data, unsigned int, void*, unsigned int, void* context);  // 0x00426610
	static void UnRegisterModelResource(SlRenderContext&, void* data);  // 0x00426650
	static unsigned int RegisterPvsData(void* data, unsigned int, void*, unsigned int, void*);  // 0x00426660
	static unsigned int UnRegisterPvsData(void*, unsigned int, void*, unsigned int, void*);  // 0x00426690
};
