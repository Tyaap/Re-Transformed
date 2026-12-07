#pragma once
// Hand-written: a chain of render buffers (the original's SlRender/SlRenderBuffer.cpp, the base of the
// SlRenderBufferChain<T> templates). The buffers sit in one array of a fixed stride; the doler hands
// out the one the game writes next while the render thread reads the others.
#include "SlCore/Common/SlThBlockingBitDoler.h"

class ISlRenderBufferCB;
class SlRenderContext;

class SlRenderBufferChainBase
{
public:
	// empty; the doler is made first (SlRuntimePrim::ms_BufferChain's initializer)
	SlRenderBufferChainBase()
	{
		m_pBuffers = 0;
		m_stride = 0;
		m_count = 0;
		m_pWriteBuffer = 0;
	}

	// the buffers set up (each with its callbacks) and locked for the render thread
	void Init(SlRenderContext& context, int count, ISlRenderBufferCB* buffers, void* data,
		unsigned int stride, SlThBlockingBitDoler::EMode mode);     // 0x004DC130
	// the buffer being written put back, the buffers unlocked and shut down
	void Shutdown(SlRenderContext& context);                              // 0x004DC210
	// the next buffer to write (0 when none is free)
	ISlRenderBufferCB* BeginWrite();                                      // 0x004DC310

	ISlRenderBufferCB* GetBuffer(int index) const
	{
		return reinterpret_cast<ISlRenderBufferCB*>(reinterpret_cast<char*>(m_pBuffers) + m_stride * index);
	}

	ISlRenderBufferCB* m_pBuffers;        // +0x0
	unsigned int m_stride;                  // +0x4
	int m_count;                            // +0x8
	ISlRenderBufferCB* m_pWriteBuffer;    // +0xC
	SlThBlockingBitDoler m_doler;         // +0x10
};
