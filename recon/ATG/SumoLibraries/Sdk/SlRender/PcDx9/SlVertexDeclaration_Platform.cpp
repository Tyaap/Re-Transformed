#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlVertexDeclaration_Platform.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlRender/Common/SlThreadScratch.h"
#include <d3d9.h>

extern const unsigned int g_SlVertexDeclaration_D3DDeclType[37] = {
	1u, 17u, 17u, 17u, 5u, 17u, 6u, 17u,
	7u, 17u, 17u, 17u, 8u, 17u, 9u, 17u,
	10u, 17u, 15u, 17u, 16u, 0u, 1u, 2u,
	3u, 14u, 17u, 17u, 17u, 17u, 17u, 17u,
	17u, 17u, 17u, 17u, 17u
};  // 0x00A6207C (by type * 4 + count)
extern const unsigned int g_SlVertexDeclaration_D3DDeclUsage[11] = {
	0u, 3u, 10u, 5u, 6u, 7u, 1u, 2u,
	4u, 11u, 5u
};  // 0x00A62030 (by usage)

SlVertexDeclaration_Platform::~SlVertexDeclaration_Platform()
{
	if (m_pDeclaration != 0)
	{
		m_pDeclaration->Release();
		m_pDeclaration = 0;
	}
}

void SlVertexDeclaration_Platform::Set(SlRenderContext& context)
{
	context.m_pDevice->SetVertexDeclaration(m_pDeclaration);
}

void __stdcall SlVertexDeclaration_Platform::Commit(SlRenderContext& context)
{
	D3DVERTEXELEMENT9* const elements = static_cast<D3DVERTEXELEMENT9*>(
		SlGraphicsAllocator_Platform_TempAlloc((m_pOwner->m_numElements + 1) * sizeof(D3DVERTEXELEMENT9), 16));
	const SlVertexAttribute* const source = m_pOwner->m_pElements;
	unsigned int i;
	for (i = 0; i < m_pOwner->m_numElements; ++i)
	{
		elements[i].Stream = source[i].m_stream;
		elements[i].Offset = source[i].m_offset;
		elements[i].Type = static_cast<BYTE>(g_SlVertexDeclaration_D3DDeclType[source[i].m_type * 4 + source[i].m_count]);
		elements[i].Method = D3DDECLMETHOD_DEFAULT;
		elements[i].Usage = static_cast<BYTE>(g_SlVertexDeclaration_D3DDeclUsage[source[i].m_usage]);
		elements[i].UsageIndex = source[i].m_usageIndex;
	}
	const D3DVERTEXELEMENT9 end = D3DDECL_END();
	elements[i] = end;
	context.m_pDevice->CreateVertexDeclaration(elements, &m_pDeclaration);
}
