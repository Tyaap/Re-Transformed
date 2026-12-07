// The water surface's shared resources: the fill block's position and bulge arrays (two halves of one allocation), the vertex declaration of its
// four vectors and the vertex and index streams it is written to.
//
// Guessed: the names of the globals and the first word of the table at 0x00BC02B4 (set to 5 here).
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Libraries/Water/Common/Water13Renderable.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlVertexElement.h"
#include "Libraries/Water/Common/Water13Quad.h"
#include "Libraries/Water/Common/WaterSimulationBatch.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include <d3d9.h>
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "Libraries/Water/Common/WaterTrail.h"
#include "Libraries/Water/Common/Water13Renderable_PlatformCommon.h"
unsigned int g_SlDisplay_BufferCount = 4u;                                // 0x00BC02B4

SlResPtr<SlVertexDeclaration> g_Water13Renderable_VertexDeclaration;   // 0x00EC0564
SlResPtr<SlVertexStream> g_Water13Renderable_Vertices;                 // 0x00EC0568
SlResPtr<SlIndexStream> g_Water13Renderable_Indices;                   // 0x00EC056C
// the block each quad fill is set up in (its patch's cull sphere and vertex count)
Water13Renderable_Platform::SimulationJobData g_Water13Renderable_FillBlock;   // 0x00EC0570
SlResPtr<SlVertexStream> g_WaterScene_RenderVertices;                       // 0x00EC0590
SlResPtr<SlIndexStream> g_WaterScene_RenderIndices;                         // 0x00EC0594

namespace
{
	const unsigned int kWorkAreaSize = 0x8820;
}

void Water13Renderable_Platform::OnCreateStaticData(SlRenderContext& context, void*)
{
	g_SlDisplay_BufferCount = 5;
	g_Water13Renderable_FillBlock.m_pPositions = static_cast<__m128*>(g_SlRenderAllocator.Alloc(kWorkAreaSize, 0x10));
	g_Water13Renderable_FillBlock.m_pBulges = g_Water13Renderable_FillBlock.m_pPositions + kWorkAreaSize / 2 / sizeof(__m128);

	g_Water13Renderable_VertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = g_Water13Renderable_VertexDeclaration->SetNumElements(context, 4);
	elements[0].Set(0, 0, SlVertexElementType_Float, 4, SlVertexElementUsage_Position);
	elements[1].Set(0, 0x10, SlVertexElementType_Float, 4, SlVertexElementUsage_Normal);
	elements[2].Set(0, 0x20, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 0x30, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord, 1);
	g_Water13Renderable_VertexDeclaration->Create(context);

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 0x8000;
	vertexParams.stride = g_Water13Renderable_VertexDeclaration->GetStreamStride(0);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 0x20000;
	g_Water13Renderable_Vertices = SlVertexStream_Create();
	g_Water13Renderable_Vertices->Create(context, &vertexParams);
	g_Water13Renderable_Indices = SlIndexStream_Create();
	g_Water13Renderable_Indices->Create(context, &indexParams);
}

void Water13Renderable_Platform::OnDestroyStaticData(SlRenderContext&, void*)
{
	if (g_Water13Renderable_FillBlock.m_pPositions != 0)
	{
		g_SlRenderAllocator.Free(g_Water13Renderable_FillBlock.m_pPositions);
	}
	g_Water13Renderable_FillBlock.m_pPositions = 0;
	g_Water13Renderable_FillBlock.m_pBulges = 0;
	g_Water13Renderable_VertexDeclaration = SlResPtr<SlVertexDeclaration>();
	g_Water13Renderable_Vertices = SlResPtr<SlVertexStream>();
	g_Water13Renderable_Indices = SlResPtr<SlIndexStream>();
}

// The renderables share two quad buffers (0x30 bytes and 4 bytes a quad), grown to the largest
// renderable's quad count and freed when the last renderable goes.
Water13Renderable_Platform::LodJobData* g_Water13Renderable_Quads;                                    // 0x00E9A94C
Water13Renderable_Platform::LodJobData** g_Water13Renderable_QuadIndices;                             // 0x00E9A950
unsigned int g_Water13Renderable_QuadCapacity;                               // 0x00E9A954
int g_Water13Renderable_Count;                                               // 0x00E9A958

// a renderable registered (its data pointer in ESI): the shared buffers grown to hold its quads
void Water13Renderable_OnRegisterData(Water13Renderable** data)
{
	if ((*data)->m_quadCount > g_Water13Renderable_QuadCapacity)
	{
		if (g_Water13Renderable_Quads != 0)
		{
			g_SlRenderAllocator.Free(g_Water13Renderable_Quads);
			if (g_Water13Renderable_QuadIndices != 0)
			{
				g_SlRenderAllocator.Free(g_Water13Renderable_QuadIndices);
			}
		}
		g_Water13Renderable_QuadCapacity = (*data)->m_quadCount;
		g_Water13Renderable_Quads = static_cast<Water13Renderable_Platform::LodJobData*>(g_SlRenderAllocator.Alloc2(g_Water13Renderable_QuadCapacity * sizeof(Water13Renderable_Platform::LodJobData), 0x10));
		g_Water13Renderable_QuadIndices = static_cast<Water13Renderable_Platform::LodJobData**>(g_SlRenderAllocator.Alloc2(g_Water13Renderable_QuadCapacity * sizeof(Water13Renderable_Platform::LodJobData*), 0x10));
	}
	++g_Water13Renderable_Count;
}

// a renderable unregistered: the last one frees the shared buffers
void Water13Renderable_OnUnregisterData()
{
	if (--g_Water13Renderable_Count == 0)
	{
		if (g_Water13Renderable_Quads != 0)
		{
			g_SlRenderAllocator.Free(g_Water13Renderable_Quads);
		}
		if (g_Water13Renderable_QuadIndices != 0)
		{
			g_SlRenderAllocator.Free(g_Water13Renderable_QuadIndices);
		}
		g_Water13Renderable_Quads = 0;
		g_Water13Renderable_QuadIndices = 0;
		g_Water13Renderable_QuadCapacity = 0;
	}
}

// the batch in ESI, the vertices in EAX, the index cursor in EDI
void WaterScene_DrawSimulation(WaterSimulationBatch* batch, unsigned int* indexCursor, void* vertices, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum,
	float depthRatio, unsigned int* vertexCursor, unsigned short* indices)
{
	batch->m_firstVertex = *vertexCursor;
	batch->m_firstIndex = *indexCursor;
	if (vertices != 0)
	{
		unsigned int lod = g_SlDisplay_BufferCount;
		if (g_WaterSceneTask_ActiveCount >= 2)
		{
			--lod;
		}
		WaterRenderable_Fill(batch->m_pData, worldView, frustum, depthRatio, vertexCursor, indexCursor, static_cast<Water13Vertex*>(vertices), indices, lod);
	}
	batch->m_vertexCount = *vertexCursor - batch->m_firstVertex;
	batch->m_indexCount = *indexCursor - batch->m_firstIndex;
}

// the context in ESI
void WaterScene_LockSimulationStreams(SlRenderContext& context, void** vertices, unsigned short** indices)
{
	// the stream globals are read where each is used, not up front (the original's order)
	SlVertexStreamLockResult vertexLock;
	g_Water13Renderable_Vertices.Get()->m_platform.Lock(context, 0, 0x8000, &vertexLock);
	SlIndexStreamLockResult indexLock;
	g_Water13Renderable_Indices.Get()->m_platform.Lock(context, 0, 0x20000, &indexLock);
	*vertices = vertexLock.data;
	*indices = static_cast<unsigned short*>(indexLock.data);
}

void WaterScene_UnlockSimulationStreams()
{
	SlVertexStream_Platform& vertexPlatform = g_Water13Renderable_Vertices.Get()->m_platform;
	if (vertexPlatform.m_pVertexBuffer != 0 && vertexPlatform.m_pVertexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", vertexPlatform.m_pVertexBuffer);
	}
	SlIndexStream_Platform& indexPlatform = g_Water13Renderable_Indices.Get()->m_platform;
	if (indexPlatform.m_pIndexBuffer != 0 && indexPlatform.m_pIndexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Index Buffer %08x Failed To Unlock", indexPlatform.m_pIndexBuffer);
	}
}

// the simulation's batch drawn from the shared simulation streams (the context in EAX, the batch in EDI)
void WaterScene_DrawSimulationBatch(SlRenderContext& context, const WaterSimulationBatch* batch)
{
	if (batch->m_indexCount == 0)
	{
		return;
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	device->SetVertexDeclaration(g_Water13Renderable_VertexDeclaration->m_platform.m_pDeclaration);
	if (g_Water13Renderable_Vertices->m_platform.m_pVertexBuffer != 0)
	{
		const unsigned int stride = g_Water13Renderable_Vertices->m_platform.m_pOwner->m_stride;
		device->SetStreamSource(0, g_Water13Renderable_Vertices->m_platform.m_pVertexBuffer, batch->m_firstVertex * stride, stride);
	}
	if (g_Water13Renderable_Indices->m_platform.m_pIndexBuffer != 0)
	{
		device->SetIndices(g_Water13Renderable_Indices->m_platform.m_pIndexBuffer);
	}
	device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, batch->m_vertexCount, batch->m_firstIndex, batch->m_indexCount / 3);
}

// the streams every trail's ribbon is written into
void WaterScene_CreateTrailStreams(SlRenderContext& context)
{
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 0xC00;
	vertexParams.stride = g_WaterTrail_VertexDeclaration->GetStreamStride(0);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 0x2FF4;
	g_WaterScene_RenderVertices = SlVertexStream_Create();
	g_WaterScene_RenderVertices->Create(context, &vertexParams);
	g_WaterScene_RenderIndices = SlIndexStream_Create();
	g_WaterScene_RenderIndices->Create(context, &indexParams);
}

void WaterScene_DestroyTrailStreams()
{
	g_WaterScene_RenderVertices = SlResPtr<SlVertexStream>();
	g_WaterScene_RenderIndices = SlResPtr<SlIndexStream>();
}

// the context in ESI
void WaterScene_LockRenderStreams(SlRenderContext& context, void** vertices, unsigned short** indices)
{
	// the stream globals are read where each is used, not up front (the original's order)
	SlVertexStreamLockResult vertexLock;
	g_WaterScene_RenderVertices.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	SlIndexStreamLockResult indexLock;
	g_WaterScene_RenderIndices.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	*vertices = vertexLock.data;
	*indices = static_cast<unsigned short*>(indexLock.data);
}

void WaterScene_UnlockRenderStreams()
{
	SlVertexStream_Platform& vertexPlatform = g_WaterScene_RenderVertices.Get()->m_platform;
	if (vertexPlatform.m_pVertexBuffer != 0 && vertexPlatform.m_pVertexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", vertexPlatform.m_pVertexBuffer);
	}
	SlIndexStream_Platform& indexPlatform = g_WaterScene_RenderIndices.Get()->m_platform;
	if (indexPlatform.m_pIndexBuffer != 0 && indexPlatform.m_pIndexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Index Buffer %08x Failed To Unlock", indexPlatform.m_pIndexBuffer);
	}
}
