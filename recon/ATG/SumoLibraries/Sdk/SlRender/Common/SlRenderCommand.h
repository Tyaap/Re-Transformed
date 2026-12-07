#pragma once
// Hand-written: the render command ring's block header and the call records placed after a payload
// (SlRenderer.h's task templates write them, SlRenderer.cpp consumes them).
// Known (SlRenderer::TaskQueueAlloc, QueueFunctionTask, AddRenderTask<T>, classCallbackCallback<T>::CallCall,
// AllocRenderTask<T>): a block starts with four words, the data the command function is given, the command
// function, the payload and the block size; the payload (when copied) follows the header, and a member call's
// record follows the payload. Assumed: every name.

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlRender/Common/classCallbackCallback.h"
#include <new>

class SlRenderer;

class SlRenderContext;

// the function a render command runs: a task gets the payload; a call with data (a member-call
// adapter: the command's m_pData set) also gets the data
typedef void (*SlRenderTaskFn)(SlRenderContext& context, void* payload);
typedef void (*SlRenderDataTaskFn)(SlRenderContext& context, void* payload, void* data);

union SlRenderCommandFn
{
	SlRenderTaskFn m_pTask;           // when the command's data is 0
	SlRenderDataTaskFn m_pDataTask;   // otherwise
};

struct SlRenderCommand
{
	void* m_pData;                  // +0x0 the third argument of the command function
	SlRenderCommandFn m_function; // +0x4
	void* m_pPayload;               // +0x8
	unsigned int m_size;            // +0xC the block size (header included)
};

// the payload area that follows a block's header
inline void* SlRenderCommandPayload(SlRenderCommand* command)
{
	return command + 1;
}

// the record placed after a payload of payloadSize bytes
template <class T>
inline T* SlRenderCommandRecord(SlRenderCommand* command, unsigned int payloadSize)
{
	return reinterpret_cast<T*>(static_cast<char*>(SlRenderCommandPayload(command)) + payloadSize);
}

// a ready call (SlRenderer::AddRenderTask's first argument): the command's data and function
struct ISlRenderCallback
{
	void* m_pData;
	SlRenderCommandFn m_function;
};

// a member task whose payload is built in place (default-constructed in the block; the lock is held until
// RenderCommand_Submit). Guessed name.
template <class T, class Payload>
Payload* SeQueueMemberRenderCommand(T* object, typename ::classCallbackCallback<T>::M member)
{
	Payload* const payload = static_cast<Payload*>(SlRenderer::AllocRenderTask(object, member, sizeof(Payload)));
	new (payload) Payload();
	return payload;
}
