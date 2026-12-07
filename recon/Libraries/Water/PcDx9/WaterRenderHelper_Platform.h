#pragma once

class SlIndexStream;
class SlRenderContext;

class WaterRenderHelper_Platform
{
public:
    static void RenderTriangleList(SlRenderContext&, unsigned int, SlIndexStream*);  // 0x004EC310
};
