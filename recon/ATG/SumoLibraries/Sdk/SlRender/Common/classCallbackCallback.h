#pragma once
// Hand-written: the render task member call record (the original's classCallbackCallback<T> with its
// static CallCall: the object, then the member pointer, called with the context and the payload).
// SlRenderer::AddRenderTask<T> places one after a task's payload and queues CallCall with it. The member
// pointer is {function, adjustment}: the record's second word is its padding.

class SlRenderContext;

template <class T>
class classCallbackCallback
{
public:
	typedef void (T::*M)(SlRenderContext&, void*);

	static void CallCall(SlRenderContext& context, void* payload, void* self)
	{
		classCallbackCallback* const callback = static_cast<classCallbackCallback*>(self);
		(callback->m_pObject->*callback->m_member)(context, payload);
	}

	T* m_pObject;
	M m_member;
};
