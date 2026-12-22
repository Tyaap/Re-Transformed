#pragma once
// a new camera from the render allocator
#include "SlCamera.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include <new>

inline SlResPtr<SlCamera> SlCamera::Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlCamera), 16);
	return SlResPtr<SlCamera>(new (memory) SlCamera());
}
