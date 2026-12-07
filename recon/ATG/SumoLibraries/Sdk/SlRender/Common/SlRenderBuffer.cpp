// The render buffer's callback interface: nine callbacks that do nothing
// unless overridden (init, shutdown, begin / end write, begin read, read complete, the render
// thread's lock and unlock and the device reset after a present), then the destructor. The render
// buffer itself is one of these:
// its index in its chain, the callbacks added to it (linked through the same field), whether the
// game is writing it, its chain and whether the render thread holds it locked. A callback starts
// unattached: the index is -1 and the rest zero.
// A chain of render buffers keeps them in one array of a fixed stride and doles out the one the
// game writes next.
// The interface, its slots and the chain are named from
// the original's symbols (ISlRenderBufferCB, SlRenderBufferChainBase).
#include "SlRender/Common/SlRenderBuffer.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRenderBufferChainBase.h"

ISlRenderBufferCB::ISlRenderBufferCB()
{
	m_pChain = 0;
	m_index = -1;
	m_unknown14 = 0;
	m_pNextQueued = 0;
	m_pNext = 0;
	m_queuedFrame = 0;
	m_unknown20 = 0;
	m_writing = 0;
	m_readPending = 0;
	m_locked = 0;
	m_unknown2C = 0;
}

ISlRenderBufferCB::~ISlRenderBufferCB()
{
}

// each buffer attached to the chain and initialised with its callbacks, then locked for the
// render thread
void SlRenderBufferChainBase::Init(SlRenderContext& context, int count, ISlRenderBufferCB* buffers, void* data,
	unsigned int stride, SlThBlockingBitDoler::EMode mode)
{
	m_stride = stride;
	m_pBuffers = buffers;
	m_count = count;
	m_pWriteBuffer = 0;
	m_doler.Init(count, mode);
	for (int index = 0; index < count; ++index)
	{
		ISlRenderBufferCB* const buffer = GetBuffer(index);
		buffer->m_queuedFrame = 0;
		buffer->m_unknown20 = 0;
		buffer->m_pChain = this;
		buffer->m_index = index;
		buffer->m_writing = 0;
		buffer->m_readPending = 0;
		buffer->cb_Init(context, data);
		for (ISlRenderBufferCB* callback = buffer->m_pNext; callback != 0; callback = callback->m_pNext)
		{
			callback->m_index = index;
			callback->cb_Init(context, data);
		}
		if (buffer->m_locked == 0)
		{
			buffer->m_locked = 1;
			buffer->cb_RT_Lock(context);
			for (ISlRenderBufferCB* callback = buffer->m_pNext; callback != 0; callback = callback->m_pNext)
			{
				callback->cb_RT_Lock(context);
			}
		}
	}
}

// the buffer being written ended and put back; each buffer (last first) unlocked, its callbacks
// shut down and taken off, then itself shut down and detached
void SlRenderBufferChainBase::Shutdown(SlRenderContext& context)
{
	if (m_pWriteBuffer != 0)
	{
		ISlRenderBufferCB* const buffer = m_pWriteBuffer;
		for (ISlRenderBufferCB* callback = buffer->m_pNext; callback != 0; callback = callback->m_pNext)
		{
			callback->cb_EndWrite(1);
		}
		buffer->cb_EndWrite(1);
		buffer->m_pChain->m_pWriteBuffer = 0;
		buffer->m_writing = 0;
		buffer->m_pChain->m_doler.PutBack(buffer->m_index);
	}
	int index = m_count;
	while (--index >= 0)
	{
		ISlRenderBufferCB* const buffer = GetBuffer(index);
		if (buffer != 0)
		{
			if (buffer->m_locked != 0)
			{
				ISlRenderBufferCB* callback = buffer->m_pNext;
				buffer->m_locked = 0;
				for (; callback != 0; callback = callback->m_pNext)
				{
					callback->cb_RT_Unlock(context);
				}
				buffer->cb_RT_Unlock(context);
			}
			ISlRenderBufferCB* callback = buffer->m_pNext;
			while (callback != 0)
			{
				ISlRenderBufferCB* const next = callback->m_pNext;
				buffer->m_pNext = next;
				callback->cb_Shutdown(context);
				callback = next;
			}
			buffer->m_pNext = 0;
			buffer->cb_Shutdown(context);
			buffer->m_pChain = 0;
			buffer->m_index = -1;
		}
	}
	m_pBuffers = 0;
	m_doler.Kill();
	m_stride = 0;
	m_count = 0;
}

// the next free buffer, marked as written and its writing begun with its callbacks'
ISlRenderBufferCB* SlRenderBufferChainBase::BeginWrite()
{
	const int index = m_doler.ClaimBit();
	if (index < 0)
	{
		return 0;
	}
	ISlRenderBufferCB* const buffer = GetBuffer(index);
	m_pWriteBuffer = buffer;
	buffer->m_writing = 1;
	buffer->cb_BeginWrite();
	for (ISlRenderBufferCB* callback = buffer->m_pNext; callback != 0; callback = callback->m_pNext)
	{
		callback->cb_BeginWrite();
	}
	return buffer;
}
