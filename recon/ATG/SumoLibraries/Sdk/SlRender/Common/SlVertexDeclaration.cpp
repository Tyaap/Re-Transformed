// Everything that is not SlVertexDeclaration itself is a
// descriptive guess: SlRenderAllocator and its member names, g_SlRenderAllocator,
// SlRender_Alloc, SlRenderAllocator::Delete, SlVertexDeclaration_Create, the g_*Count counters,
// all m_* field names and the locals. The reference returned by the create
// function is most likely a smart-pointer class in the original; it is a plain pointer here.
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include <d3d9.h>
#include <new>

#include "SlInterlocked.h"

#include "SlConstantBuffer.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlRenderAllocator.h"
#include "SlResourceCounter.h"
SlInterlockedS32 g_SlTexturePool_Count;         // 0x00EBEF14  live SlRender allocations
extern const unsigned int g_SlVertexElementTypeSize[9] = { 1, 2, 1, 2, 2, 4, 4, 1, 1 }; // 0x00A621B0

SlVertexDeclaration::SlVertexDeclaration()
{
	m_numElements = 0;
	m_pElements = 0;
	m_platform.m_pOwner = this;
	m_platform.m_pDeclaration = 0;
	InterlockedIncrement(&g_SlVertexDeclarationCounter.m_count);
}

SlVertexDeclaration::~SlVertexDeclaration()
{
	InterlockedDecrement(&g_SlVertexDeclarationCounter.m_count);

	if (m_pElements != 0)
	{
		g_SlRenderAllocator.Free(m_pElements);
	}

	// m_platform's destructor releases the Direct3D declaration
}

template void SlRenderAllocator::Delete<SlVertexDeclaration>(SlVertexDeclaration* object);   // 0x004259E0
template void SlRenderAllocator::Delete<SlConstantBuffer>(SlConstantBuffer* object);         // 0x00421630

void* SlRender_Alloc(unsigned int size, unsigned int alignment)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const memory = g_pGlobalAllocator->Alloc(size, alignment, 0, 0);
	g_SlTexturePool_Count.Increment();
	return memory;
}

void SlTexturePool_Free(void* texture);                                     // 0x00440BC0

// the render library's allocator until SlRenderer::Init installs the game's
SlRenderAllocator g_SlRenderAllocator = { SlRender_Alloc, SlRender_Alloc, SlTexturePool_Free };   // 0x00BC1B58

SlResPtr<SlVertexDeclaration> SlVertexDeclaration_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlVertexDeclaration), 0x10);
	return SlResPtr<SlVertexDeclaration>(new (memory) SlVertexDeclaration());
}

void SlTexturePool_Free(void* texture)
{
	if (texture != 0)
	{
		g_SlTexturePool_Count.Decrement();
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(texture, 0);
	}
}

SlVertexElement* SlVertexDeclaration::SetNumElements(SlRenderContext&, unsigned int count)
{
	m_numElements = count;
	m_pElements = static_cast<SlVertexElement*>(g_SlRenderAllocator.Alloc(count * sizeof(SlVertexElement), 0x10));
	return m_pElements;
}

void SlVertexDeclaration::Create(SlRenderContext& context)
{
	m_platform.Create(context);
}

unsigned int SlVertexDeclaration::GetStreamStride(unsigned int stream) const
{
	unsigned int stride = 0;
	const SlVertexElement* element = m_pElements;
	for (unsigned int i = m_numElements; i != 0; --i, ++element)
	{
		if (element->m_stream == stream)
		{
			const unsigned int end = element->m_count * g_SlVertexElementTypeSize[element->m_type] + element->m_offset;
			if (end > stride)
			{
				stride = end;
			}
		}
	}
	return stride;
}
