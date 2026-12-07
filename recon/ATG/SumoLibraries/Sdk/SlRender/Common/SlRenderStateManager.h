#pragma once

class SlRenderContext;
class SlRenderState;
class SlRenderStateBlock;

class SlRenderStateManager
{
public:
    static SlRenderStateBlock ms_tDefaultState;  // 0x00BC1320
    static void PushState(SlRenderContext&, SlRenderState&, unsigned int);  // 0x004478A0
    static void PopState(SlRenderContext&, unsigned int);  // 0x00447A10
};
