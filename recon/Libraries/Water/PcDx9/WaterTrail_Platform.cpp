#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Libraries/Water/Common/WaterTrailTypes.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <d3d9.h>
#include "Libraries/Water/Common/WaterTrail.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"

WaterTrail_Platform::WaterTrail_Platform(::WaterTrail& trail)
	: m_pOwner(&trail), m_vertexCount(0), m_firstVertex(0), m_firstIndex(0)
{
}

// the trail's ribbon written at the cursors, which move past it
void WaterTrail_Platform::BuildMesh(unsigned int& vertexCursor, unsigned int& indexCursor, WaterTrailVertex* vertices, unsigned short* indices)
{
	m_firstVertex = vertexCursor;
	m_firstIndex = indexCursor;
	WaterTrail_Fill(m_pOwner, &vertexCursor, &indexCursor, vertices, indices);
	m_vertexCount = vertexCursor - m_firstVertex;
}

// the ribbon drawn from the shared render streams
void WaterTrail_Platform::Render(SlRenderContext& context)
{
	if (m_vertexCount == 0)
	{
		return;
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	device->SetVertexDeclaration(g_WaterTrail_VertexDeclaration->m_platform.m_pDeclaration);
	if (g_WaterScene_RenderVertices->m_platform.m_pVertexBuffer != 0)
	{
		const unsigned int stride = g_WaterScene_RenderVertices->m_platform.m_pOwner->m_stride;
		device->SetStreamSource(0, g_WaterScene_RenderVertices->m_platform.m_pVertexBuffer, m_firstVertex * stride, stride);
	}
	if (g_WaterScene_RenderIndices->m_platform.m_pIndexBuffer != 0)
	{
		device->SetIndices(g_WaterScene_RenderIndices->m_platform.m_pIndexBuffer);
	}
	device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, m_firstIndex, (m_vertexCount * 4 - 0xC) / 3);
}
