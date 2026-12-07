#pragma once
// Hand-written (included by the generated SlVertexDeclaration.h: docs/Overrides.csv include row). A
// vertex declaration's last reference dropped: SlRenderAllocator::Delete<SlVertexDeclaration>.
// The PC calls it out of line only in the SlRender, SlModel and Water objects (30 calls, /GL libraries); the
// other 111 releases inline it (destructor, then the render allocator's free).
#include "SlRenderAllocator.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SlVertexDeclaration;

template <>
struct SlResPtrFree<SlVertexDeclaration>
{
	static void Free(SlVertexDeclaration* declaration)
	{
		g_SlRenderAllocator.Delete(declaration);
	}
};
