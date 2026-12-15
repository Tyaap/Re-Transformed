#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Libraries/Water/Common/WaterTrailTypes.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Water/Common/WaterTrail.h"
#include "Water13Renderable_Platform.h"
#include <d3d9.h>

WaterTrail_Platform::WaterTrail_Platform(WaterTrail& trail)
	: m_pOwner(&trail), m_vertexCount(0), m_firstVertex(0), m_firstIndex(0), m_indexCount(0)
{
}

// the trail's ribbon written at the cursors, which move past it
void WaterTrail_Platform::BuildMesh(unsigned int& vertexCursor, unsigned int& indexCursor, WaterTrailVertex* vertices, unsigned short* indices)
{
	m_firstVertex = vertexCursor;
	m_firstIndex = indexCursor;
	WaterTrail_Fill(m_pOwner, &vertexCursor, &indexCursor, vertices, indices);
	m_vertexCount = vertexCursor - m_firstVertex;
	m_indexCount = indexCursor - m_firstIndex;
}

// The ribbon drawn from the shared render streams. Not the original's count of triangles, (vertices * 4 - 12) / 3, which
// is a one-segment trail's: each segment more has a quad fewer, so a longer trail drew on into the indices of the trail
// after it, quads that joined its newest segment to the start of the next (a long straight streak behind a boat, there
// from each new segment until it was longer than the overrun).
void WaterTrail_Platform::Render(SlRenderContext& context)
{
	if (m_indexCount == 0)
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
	device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, m_firstIndex, m_indexCount / 3);
}
