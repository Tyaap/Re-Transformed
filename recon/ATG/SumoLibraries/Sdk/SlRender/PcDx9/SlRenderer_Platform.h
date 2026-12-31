#pragma once

class SlConstantBuffer;
class SlRenderContext;
class SlRenderTarget;
class SlRenderTargetClear;
class SlViewport;

class SlRenderer_Platform
{
public:
	static void PreShutdown(SlRenderContext&, void*);  // 0x00448450
	static void SetRenderTarget(SlRenderContext&, const SlRenderTarget&, const SlViewport*);  // 0x00448490
	static void ClearRenderTarget(SlRenderContext&, const SlRenderTargetClear&);  // 0x004487F0
	static void SetViewport(SlRenderContext&, const SlViewport&);  // 0x004488D0
	static void SetConstantBuffer(SlRenderContext&, unsigned int, SlConstantBuffer*);  // 0x004489D0

	static unsigned int ms_iRenderTargetSize[2];  // 0x00E9A908
};

int SlRenderTarget_Equal(const SlRenderTarget& a, const SlRenderTarget& b);  // 0x00442A70

struct SlDefaultTextureEntry;
extern SlDefaultTextureEntry g_SlRenderer_DefaultTexture;  // 0x00BC1DA4
