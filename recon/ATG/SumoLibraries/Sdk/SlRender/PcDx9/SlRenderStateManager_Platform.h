#pragma once

class SlRenderContext;
class SlRenderStateBlock;

class SlRenderStateManager_Platform
{
public:
	static void SetState(SlRenderContext& context, SlRenderStateBlock& block, unsigned int applyAll);  // 0x0044A080
	static void SetHighFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock);  // 0x0044A150
	static void SetMidFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock);  // 0x0044A3D0
	static void SetLowFrequencyStateBlock(SlRenderContext& context, SlRenderStateBlock& block, SlRenderStateBlock& changedBlock);  // 0x0044A540
	static unsigned int ms_tCurrentState[4];  // 0x00E990E8
};
