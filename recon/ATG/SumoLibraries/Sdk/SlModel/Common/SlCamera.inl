#pragma once
// Hand-written. A new camera from the render allocator (only its first 0x50 bytes are the camera): a
// header function; out of line on the PC at 0x0055AC50, with its one user
// SeWindow_Tasks_Create.cpp.
#include "SlCamera.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include <new>

inline SlResPtr<SlCamera > SlCamera::Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(0x50, 0x10);
	return SlResPtr<SlCamera >(new (memory) SlCamera());
}
