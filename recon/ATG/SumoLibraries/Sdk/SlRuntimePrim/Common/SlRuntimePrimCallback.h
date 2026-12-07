#pragma once
// Hand-written (docs/Overrides.csv: hand). What listens to the runtime primitives' buffers (the original's
// ISlRuntimePrimCallback, added with SlRuntimePrim::AddCallback). The PC build has no AddCallback,
// so its list stays empty; the slots are known from the calls made on it. Guessed: the slot names
// (from the matching calls of SlRuntimePrimRenderBuffer).
class SlRenderContext;

class ISlRuntimePrimCallback
{
public:
	virtual void cb_Init(SlRenderContext& context, unsigned int frames) = 0;  // init callback
	virtual void cb_Shutdown(SlRenderContext& context, unsigned int frames) = 0;  // shutdown callback
	virtual void cb_BeginWrite(int index) = 0;  // begin-write callback
	virtual void cb_EndWrite(int index) = 0;  // end-write callback
	virtual void cb_ReadComplete(SlRenderContext& context, int index) = 0;  // read complete callback

	ISlRuntimePrimCallback* m_pNext;                                      // +0x4
};
