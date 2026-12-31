#pragma once

class SlIndexStream;
class SlRenderContext;

class WaterRenderHelper_Platform
{
public:
	static void RenderTriangleList(SlRenderContext& context, unsigned int count, SlIndexStream* stream);  // 0x004EC310
};
