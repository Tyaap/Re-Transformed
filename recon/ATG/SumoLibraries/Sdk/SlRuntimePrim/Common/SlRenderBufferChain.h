#pragma once
// Hand-written: a chain of render buffers of one type (the original's SlRenderBufferChain<T>, whose
// destructor names the only instance, SlRuntimePrim::ms_BufferChain). The base's constructor is
// the empty chain; this adds the block of buffers the chain owns.
#include "SlRender/Common/SlRenderBufferChainBase.h"

template <class T>
class SlRenderBufferChain : public SlRenderBufferChainBase
{
public:
	SlRenderBufferChain() : m_pStorage(0)
	{
	}

	void Init(SlRenderContext& context, int count, void* data, SlThBlockingBitDoler::EMode mode)
	{
		m_pStorage = new T[count];
		SlRenderBufferChainBase::Init(context, count, m_pStorage, data, sizeof(T), mode);
	}

	T* m_pStorage;                          // +0x30
};
