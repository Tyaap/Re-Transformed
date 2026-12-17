#pragma once
#include "xmmintrin.h"

template <class T>
class SlResPtr;
class SlVertexDeclaration;
class SlVertexStream;
class SlIndexStream;
class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }
class Water13Renderable;
struct WaterSimulationBatch;
struct Water13QuadPatch;

class Water13Renderable_Platform
{
public:
	struct SimulationJobData
	{
		__m128 m_cullSphere;
		unsigned int m_count;
		__m128 *m_pPositions;
		__m128 *m_pBulges;
		char m_pad1C[4];
	};
	// One quad of a water renderable's level-of-detail grid, 0x30 bytes. The renderables share an array of them
	// (sm_pLodJobData) and an array of pointers to the visible ones (sm_pSortedLodJobData), which
	// the grid update (Water13Renderable_SelectQuads) sorts by detail, highest first, and then sizes: 1 << level cells
	// a side, (cells + 1)^2 vertices, the indices of the inner cells plus the edges stitched to each neighbour's level.
	// Guessed: the member names.
	struct LodJobData
	{
		void WriteIndexes(unsigned short* indices, unsigned int firstVertex) const;  // 0x00468420
		const Water13QuadPatch* m_pPatch; // +0x0
		float m_detail; // +0x4 the sort key (rounded into the level)
		unsigned char m_neighbourLevel[4]; // +0x8 the four neighbours' levels
		unsigned char m_level; // +0xC
		unsigned char m_mirrorX; // +0xD the cells' diagonals run the other way
		unsigned char m_mirrorY; // +0xE
		char m_padF;
		float m_blend; // +0x10 towards the next level
		float m_neighbourBlend[4]; // +0x14 the four neighbours' blends
		unsigned int m_cells; // +0x24 a side
		unsigned int m_vertices; // +0x28
		unsigned int m_indices; // +0x2C
	};
	static void OnCreateStaticData(SlRenderContext&, void*);  // 0x00469A20
	static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x00469CD0

	static int sm_iCurrentMaxLod;  // 0x00BC02B4
	// Not in the original: the levels taken off the finest water grid level (<graphics><waterlevel>: 3 one added, 2 none,
	// 1 one, 0 two; each halves the cells of the quads nearest the camera)
	static int s_maxLodDrop;
	// the vertices and indices the simulation streams hold
	static unsigned int GetMostVertices();
	static unsigned int GetMostIndices();
	static SlResPtr<SlVertexDeclaration> sm_pVertexDeclaration;  // 0x00EC0564
	static SlResPtr<SlVertexStream> sm_pVertexStream;  // 0x00EC0568
	static SlResPtr<SlIndexStream> sm_pIndexStream;  // 0x00EC056C
	static SimulationJobData sm_tSimulationJobData;  // 0x00EC0570
	static LodJobData* sm_pLodJobData;  // 0x00E9A94C
	static LodJobData** sm_pSortedLodJobData;  // 0x00E9A950
	static unsigned int sm_uiMaxLodJobCount;  // 0x00E9A954
	static unsigned int sm_uiInstanceCount;  // 0x00E9A958
};

void Water13Renderable_OnRegisterData(Water13Renderable** data);  // 0x00469D90
void Water13Renderable_OnUnregisterData();  // 0x00469E10
void WaterScene_LockSimulationStreams(SlRenderContext& context, void** vertices, unsigned short** indices);  // 0x00469EC0
void WaterScene_UnlockSimulationStreams();  // 0x00469F10
void WaterScene_DrawSimulationBatch(SlRenderContext& context, const WaterSimulationBatch* batch);  // 0x00469F70
void WaterScene_CreateTrailStreams(SlRenderContext& context);  // 0x0046A090
void WaterScene_DestroyTrailStreams();  // 0x0046A240
void WaterScene_LockRenderStreams(SlRenderContext& context, void** vertices, unsigned short** indices);  // 0x0046A2B0
void WaterScene_UnlockRenderStreams();  // 0x0046A300

extern SlResPtr<SlVertexStream> g_WaterScene_RenderVertices;  // 0x00EC0590
extern SlResPtr<SlIndexStream> g_WaterScene_RenderIndices;  // 0x00EC0594
void WaterScene_DrawSimulation(WaterSimulationBatch* batch, unsigned int* indexCursor, void* vertices, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum, float depthRatio, unsigned int* vertexCursor, unsigned short* indices);
