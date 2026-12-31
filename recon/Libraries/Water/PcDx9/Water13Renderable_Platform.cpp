// The water surface's shared resources: the fill block's position and bulge arrays (two halves of one allocation),
// the vertex declaration of its four vectors and the vertex and index streams it is written to.
//
// sm_iCurrentMaxLod is the water's maximum level of detail (4, raised to 5 here; one less while two or more water
// scene tasks run). Guessed: the names of the WaterScene_ globals.
#include "Water13Renderable_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Libraries/Water/Common/Water13Renderable.h"
#include "Libraries/Water/Common/WaterSceneThread.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlVertexElement.h"
#include "Libraries/Water/Common/Water13Quad.h"
#include "Libraries/Water/Common/WaterSimulationBatch.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "Libraries/Water/Common/WaterTrail.h"
#include "Libraries/Water/Common/Water13Renderable_PlatformCommon.h"
#include <d3d9.h>

namespace
{
	// Not in the original (34848, for 33 x 33 vertices): a position and a bulge for each of a quad's 65 x 65
	const unsigned int kWorkAreaSize = 65 * 65 * 2 * sizeof(__m128);
}

// not in the original (32768 and 0x20000 always): four times as many with the extra level
unsigned int Water13Renderable_Platform::GetMostVertices() { return s_maxLodDrop < 0 ? 32768 * 4 : 32768; }
unsigned int Water13Renderable_Platform::GetMostIndices() { return s_maxLodDrop < 0 ? 0x20000 * 4 : 0x20000; }

int Water13Renderable_Platform::sm_iCurrentMaxLod = 4;  // 0x00BC02B4
int Water13Renderable_Platform::s_maxLodDrop = 0;

SlResPtr<SlVertexDeclaration> Water13Renderable_Platform::sm_pVertexDeclaration;  // 0x00EC0564
SlResPtr<SlVertexStream> Water13Renderable_Platform::sm_pVertexStream;  // 0x00EC0568
SlResPtr<SlIndexStream> Water13Renderable_Platform::sm_pIndexStream;  // 0x00EC056C
// the block each quad fill is set up in (its patch's cull sphere and vertex count)
Water13Renderable_Platform::SimulationJobData Water13Renderable_Platform::sm_tSimulationJobData;  // 0x00EC0570
SlResPtr<SlVertexStream> WaterTrail_Platform::sm_pVertexStream;  // 0x00EC0590
SlResPtr<SlIndexStream> WaterTrail_Platform::sm_pIndexStream;  // 0x00EC0594

// The renderables share two quad buffers (0x30 bytes and 4 bytes a quad), grown to the largest
// renderable's quad count and freed when the last renderable goes.
Water13Renderable_Platform::LodJobData* Water13Renderable_Platform::sm_pLodJobData;  // 0x00E9A94C
Water13Renderable_Platform::LodJobData** Water13Renderable_Platform::sm_pSortedLodJobData;  // 0x00E9A950
unsigned int Water13Renderable_Platform::sm_uiMaxLodJobCount;  // 0x00E9A954
unsigned int Water13Renderable_Platform::sm_uiInstanceCount;  // 0x00E9A958

void Water13Renderable_Platform::OnCreateStaticData(SlRenderContext& context, void*)
{
	sm_iCurrentMaxLod = 5;
	sm_tSimulationJobData.m_pPositions = static_cast<__m128*>(g_SlRenderAllocator.Alloc(kWorkAreaSize, 16));
	sm_tSimulationJobData.m_pBulges = sm_tSimulationJobData.m_pPositions + kWorkAreaSize / 2 / sizeof(__m128);

	sm_pVertexDeclaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = sm_pVertexDeclaration->Open(context, 4);
	elements[0].Set(0, 0, SlVertexElementType_Float, 4, SlVertexElementUsage_Position);
	elements[1].Set(0, 16, SlVertexElementType_Float, 4, SlVertexElementUsage_Normal);
	elements[2].Set(0, 32, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord);
	elements[3].Set(0, 48, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord, 1);
	sm_pVertexDeclaration->Close(context);

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = GetMostVertices();
	vertexParams.stride = sm_pVertexDeclaration->GetStride(0);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = GetMostIndices();
	sm_pVertexStream = SlVertexStream_Create();
	sm_pVertexStream->Create(context, &vertexParams);
	sm_pIndexStream = SlIndexStream_Create();
	sm_pIndexStream->Create(context, &indexParams);
}

void Water13Renderable_Platform::OnDestroyStaticData(SlRenderContext&, void*)
{
	if (sm_tSimulationJobData.m_pPositions != 0)
	{
		g_SlRenderAllocator.Free(sm_tSimulationJobData.m_pPositions);
	}
	sm_tSimulationJobData.m_pPositions = 0;
	sm_tSimulationJobData.m_pBulges = 0;
	sm_pVertexDeclaration = SlResPtr<SlVertexDeclaration>();
	sm_pVertexStream = SlResPtr<SlVertexStream>();
	sm_pIndexStream = SlResPtr<SlIndexStream>();
}

// a renderable registered: the shared buffers grown to hold its quads
void Water13Renderable_OnRegisterData(Water13Renderable** data)
{
	if ((*data)->m_quadCount > Water13Renderable_Platform::sm_uiMaxLodJobCount)
	{
		WaterSceneTask_WaitIdle();
		if (Water13Renderable_Platform::sm_pLodJobData != 0)
		{
			g_SlRenderAllocator.Free(Water13Renderable_Platform::sm_pLodJobData);
			if (Water13Renderable_Platform::sm_pSortedLodJobData != 0)
			{
				g_SlRenderAllocator.Free(Water13Renderable_Platform::sm_pSortedLodJobData);
			}
		}
		Water13Renderable_Platform::sm_uiMaxLodJobCount = (*data)->m_quadCount;
		Water13Renderable_Platform::sm_pLodJobData =
			static_cast<Water13Renderable_Platform::LodJobData*>(g_SlRenderAllocator.Alloc2(Water13Renderable_Platform::sm_uiMaxLodJobCount * sizeof(Water13Renderable_Platform::LodJobData), 16));
		Water13Renderable_Platform::sm_pSortedLodJobData =
			static_cast<Water13Renderable_Platform::LodJobData**>(g_SlRenderAllocator.Alloc2(Water13Renderable_Platform::sm_uiMaxLodJobCount * sizeof(Water13Renderable_Platform::LodJobData*), 16));
	}
	++Water13Renderable_Platform::sm_uiInstanceCount;
}

// a renderable unregistered: the last one frees the shared buffers
void Water13Renderable_OnUnregisterData()
{
	if (--Water13Renderable_Platform::sm_uiInstanceCount == 0)
	{
		WaterSceneTask_WaitIdle();
		if (Water13Renderable_Platform::sm_pLodJobData != 0)
		{
			g_SlRenderAllocator.Free(Water13Renderable_Platform::sm_pLodJobData);
		}
		if (Water13Renderable_Platform::sm_pSortedLodJobData != 0)
		{
			g_SlRenderAllocator.Free(Water13Renderable_Platform::sm_pSortedLodJobData);
		}
		Water13Renderable_Platform::sm_pLodJobData = 0;
		Water13Renderable_Platform::sm_pSortedLodJobData = 0;
		Water13Renderable_Platform::sm_uiMaxLodJobCount = 0;
	}
}

void Water13Renderable_Platform_BuildMesh(WaterSimulationBatch* batch, unsigned int* indexCursor, void* vertices, const SlSimdMath::SlMatrix4& worldView,
	const SlSimdMath::SlMatrix4& frustum,
	float depthRatio, unsigned int* vertexCursor, unsigned short* indices)
{
	batch->m_firstVertex = *vertexCursor;
	batch->m_firstIndex = *indexCursor;
	if (vertices != 0)
	{
		int lod = Water13Renderable_Platform::sm_iCurrentMaxLod;
		if (WaterSceneTask::sm_uiActiveWindowCount >= 2)
		{
			--lod;
		}
		// not in the original: <graphics><waterlevel>
		lod -= Water13Renderable_Platform::s_maxLodDrop;
		lod = lod < 0 ? 0 : lod;
		WaterRenderable_Fill(batch->m_pData, worldView, frustum, depthRatio, vertexCursor, indexCursor, static_cast<Water13Vertex*>(vertices), indices, lod);
	}
	batch->m_vertexCount = *vertexCursor - batch->m_firstVertex;
	batch->m_indexCount = *indexCursor - batch->m_firstIndex;
}

void Water13Renderable_Platform_LockBuffers(SlRenderContext& context, void** vertices, unsigned short** indices)
{
	SlVertexLock vertexLock;
	Water13Renderable_Platform::sm_pVertexStream.Get()->m_platform.Lock(context, 0, Water13Renderable_Platform::GetMostVertices(), &vertexLock);
	SlIndexLock indexLock;
	Water13Renderable_Platform::sm_pIndexStream.Get()->m_platform.Lock(context, 0, Water13Renderable_Platform::GetMostIndices(), &indexLock);
	*vertices = vertexLock.data;
	*indices = static_cast<unsigned short*>(indexLock.data);
}

void Water13Renderable_Platform_UnlockBuffers()
{
	SlVertexStream_Platform& vertexPlatform = Water13Renderable_Platform::sm_pVertexStream.Get()->m_platform;
	if (vertexPlatform.m_pVertexBuffer != 0 && vertexPlatform.m_pVertexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", vertexPlatform.m_pVertexBuffer);
	}
	SlIndexStream_Platform& indexPlatform = Water13Renderable_Platform::sm_pIndexStream.Get()->m_platform;
	if (indexPlatform.m_pIndexBuffer != 0 && indexPlatform.m_pIndexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Index Buffer %08x Failed To Unlock", indexPlatform.m_pIndexBuffer);
	}
}

// the simulation's batch drawn from the shared simulation streams
void Water13Renderable_Platform_Render(SlRenderContext& context, const WaterSimulationBatch* batch)
{
	if (batch->m_indexCount == 0)
	{
		return;
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	device->SetVertexDeclaration(Water13Renderable_Platform::sm_pVertexDeclaration->m_platform.m_pDeclaration);
	if (Water13Renderable_Platform::sm_pVertexStream->m_platform.m_pVertexBuffer != 0)
	{
		const unsigned int stride = Water13Renderable_Platform::sm_pVertexStream->m_platform.m_pOwner->m_stride;
		device->SetStreamSource(0, Water13Renderable_Platform::sm_pVertexStream->m_platform.m_pVertexBuffer, batch->m_firstVertex * stride, stride);
	}
	if (Water13Renderable_Platform::sm_pIndexStream->m_platform.m_pIndexBuffer != 0)
	{
		device->SetIndices(Water13Renderable_Platform::sm_pIndexStream->m_platform.m_pIndexBuffer);
	}
	device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, batch->m_vertexCount, batch->m_firstIndex, batch->m_indexCount / 3);
}

// the streams every trail's ribbon is written into
void WaterTrail_Platform_OnCreateStaticData(SlRenderContext& context)
{
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 3072;
	vertexParams.stride = WaterTrail::sm_pVertexDeclaration->GetStride(0);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 12276;
	WaterTrail_Platform::sm_pVertexStream = SlVertexStream_Create();
	WaterTrail_Platform::sm_pVertexStream->Create(context, &vertexParams);
	WaterTrail_Platform::sm_pIndexStream = SlIndexStream_Create();
	WaterTrail_Platform::sm_pIndexStream->Create(context, &indexParams);
}

void WaterTrail_Platform_OnDestroyStaticData()
{
	WaterTrail_Platform::sm_pVertexStream = SlResPtr<SlVertexStream>();
	WaterTrail_Platform::sm_pIndexStream = SlResPtr<SlIndexStream>();
}

void WaterTrail_Platform_LockBuffers(SlRenderContext& context, void** vertices, unsigned short** indices)
{
	SlVertexLock vertexLock;
	WaterTrail_Platform::sm_pVertexStream.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	SlIndexLock indexLock;
	WaterTrail_Platform::sm_pIndexStream.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	*vertices = vertexLock.data;
	*indices = static_cast<unsigned short*>(indexLock.data);
}

void WaterTrail_Platform_UnlockBuffers()
{
	SlVertexStream_Platform& vertexPlatform = WaterTrail_Platform::sm_pVertexStream.Get()->m_platform;
	if (vertexPlatform.m_pVertexBuffer != 0 && vertexPlatform.m_pVertexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", vertexPlatform.m_pVertexBuffer);
	}
	SlIndexStream_Platform& indexPlatform = WaterTrail_Platform::sm_pIndexStream.Get()->m_platform;
	if (indexPlatform.m_pIndexBuffer != 0 && indexPlatform.m_pIndexBuffer->Unlock() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "Index Buffer %08x Failed To Unlock", indexPlatform.m_pIndexBuffer);
	}
}
