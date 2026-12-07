#pragma once
// Hand-written. Inline members of the runtime primitive classes, used by the render thread's frame task
// (SeWindow_Tasks_RenderMain.cpp): the PC copies (BeginRead 0x0055E3E0, SlPrimitivePool::Render 0x0055EB50,
// SetReadBuffer 0x0055EC80) sit in that file's block.
#include "SlRender/Common/SlRenderBuffer.h"

#include "SlRuntimePrim.h"
#include "SlRuntimePrim/Common/SlRuntimePrim_RenderTasks.h"
#include "SlRender/Common/SlPrimitive.h"
#include <new>

void SlRenderList_Append(SlRenderContext& context, ISlRenderBufferCB* buffer);   // 0x00443BD0
#include "SlRender/Common/SlThreadScratch.h"
#include "SlCore/Common/SlDebug.h"

// Reading a buffer on the render thread starts once: any lock goes first (the buffer's chain, then
// the buffer), then the buffer joins the frame's list and it and its chain hear of the read.
inline void ISlRenderBufferCB::BeginRead(SlRenderContext& context)
{
	if (m_readPending != 0)
	{
		return;
	}
	if (m_locked != 0)
	{
		m_locked = 0;
		for (ISlRenderBufferCB* next = m_pNext; next != 0; next = next->m_pNext)
		{
			next->cb_RT_Unlock(context);
		}
		cb_RT_Unlock(context);
	}
	m_writing = 3;
	m_readPending = 1;
	SlRenderList_Append(context, this);
	cb_BeginRead(context);
	for (ISlRenderBufferCB* next = m_pNext; next != 0; next = next->m_pNext)
	{
		next->cb_BeginRead(context);
	}
}

// The buffer to draw from this frame, unless the device was reset since it was written.
inline void SlRuntimePrim::SetReadBuffer(SlRenderContext& context, SlRuntimePrimRenderBuffer* buffer)
{
	ms_pReadBuffer = buffer;
	if (buffer == 0)
	{
		return;
	}
	if (buffer->m_posCol.IsLost())
	{
		buffer->m_posCol.Forget();
		buffer->m_bLost = 1;
	}
	else
	{
		buffer->m_bLost = buffer->m_bLost != 0 ? 1 : 0;
	}
	if (buffer->m_posColTex.IsLost())
	{
		buffer->m_posColTex.Forget();
		buffer->m_bLost = 1;
	}
	else
	{
		buffer->m_bLost = buffer->m_bLost != 0 ? 1 : 0;
	}
	buffer->BeginRead(context);
	if (buffer->m_bLost != 0)
	{
		ms_pReadBuffer = 0;
		SlDebugPrintf(0, "Device Reset occurred! RuntimePrims have been discarded.");
	}
}

// The pool's primitives for a view (key 0: for any view, when asked for): each made on a scratch
// primitive and drawn, between its callback's two calls when it has one.
inline void SlPrimitivePool::Render(SlRenderContext& context, unsigned int view, int includeUnkeyed)
{
	for (int i = 0; i <= m_current; ++i)
	{
		SlRtPrimitive* const params = (*m_pPrimitives)[i];
		if ((params->m_sortKey == 0 && includeUnkeyed != 0) || params->m_sortKey == view)
		{
			SlPrimitive* const primitive = SlThreadScratch_New<SlPrimitive>(1);
			if (params->m_callback != 0)
			{
				params->m_callback(params, context, false);
				primitive->Create(context, params);
				primitive->Draw(context);
				params->m_callback(params, context, true);
			}
			else
			{
				primitive->Create(context, params);
				primitive->Draw(context);
			}
			SlThreadScratch_Delete(primitive, 1);
		}
	}
}
