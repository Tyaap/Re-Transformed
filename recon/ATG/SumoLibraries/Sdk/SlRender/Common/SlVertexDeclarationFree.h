#pragma once
// A vertex declaration's last reference dropped: SlRenderAllocator::Delete<SlVertexDeclaration>.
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
