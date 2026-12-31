#pragma once

class SlRenderContext;
class SlRenderState;
class SlRenderStateBlock;

class SlRenderStateManager
{
public:
	static SlRenderStateBlock ms_tDefaultState;  // 0x00BC1320
	static void PushState(SlRenderContext& context, SlRenderState& state, unsigned int apply);  // 0x004478A0
	static void PopState(SlRenderContext& context, unsigned int apply);  // 0x00447A10
};
