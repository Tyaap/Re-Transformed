#pragma once

class SlConstantBuffer;
class SlRenderContext;
class SlRenderTarget;
class SlRenderTargetClear;
class SlViewport;

class SlRenderer_Platform
{
public:
	static void PreShutdown(SlRenderContext& context, void*);  // 0x00448450
	static void SetRenderTarget(SlRenderContext& context, const SlRenderTarget& target, const SlViewport* viewport);  // 0x00448490
	static void ClearRenderTarget(SlRenderContext& context, const SlRenderTargetClear& clear);  // 0x004487F0
	static void SetViewport(SlRenderContext& context, const SlViewport& viewport);  // 0x004488D0
	static void SetConstantBuffer(SlRenderContext& context, unsigned int slot, SlConstantBuffer* buffer);  // 0x004489D0

	static unsigned int ms_iRenderTargetSize[2];  // 0x00E9A908
};

int SlRenderTarget_Equal(const SlRenderTarget& a, const SlRenderTarget& b);  // 0x00442A70

struct SlDefaultTextureEntry;
extern SlDefaultTextureEntry g_SlRenderer_DefaultTexture;  // 0x00BC1DA4
