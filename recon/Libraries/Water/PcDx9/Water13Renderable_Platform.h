#pragma once
#include "xmmintrin.h"

class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }
class Water13Renderable;
struct WaterSimulationBatch;
struct Water13QuadPatch;

class Water13Renderable_Platform
{
public:
    struct SimulationJobData { __m128 m_cullSphere; unsigned int m_count; __m128 *m_pPositions; __m128 *m_pBulges; char m_pad1C[4]; };
    // Wii U LodJobData (WriteIndexes__17Water13Renderable 0x0231AE0C reads +0x24; on PC WriteIndexes is a member, the quad in ecx): one quad of a water renderable's level-of-detail grid, 0x30 bytes. The
    // renderables share an array of them (g_Water13Renderable_Quads) and an array of
    // pointers to the visible ones (g_Water13Renderable_QuadIndices), which the grid
    // update (Water13Renderable_SelectQuads) sorts by detail, highest first, and then
    // sizes: 1 << level cells a side, (cells + 1)^2 vertices, the indices of the inner cells plus the
    // edges stitched to each neighbour's level.
    // Known: the offsets the grid update and the sort use, the struct name (Wii U). Guessed: the member
    // names. Not verified against
    // the running game.
    struct LodJobData
    {
        void WriteIndexes(unsigned short* indices, unsigned int firstVertex) const;  // 0x00468420
        const Water13QuadPatch* m_pPatch;      // +0x0
        float m_detail;                         // +0x4 the sort key (rounded into the level)
        unsigned char m_neighbourLevel[4];      // +0x8 the four neighbours' levels
        unsigned char m_level;                  // +0xC
        unsigned char m_mirrorX;                // +0xD the cells' diagonals run the other way
        unsigned char m_mirrorY;                // +0xE
        char m_padF;
        float m_blend;                          // +0x10 towards the next level
        float m_neighbourBlend[4];              // +0x14 the four neighbours' blends
        unsigned int m_cells;                   // +0x24 a side
        unsigned int m_vertices;                // +0x28
        unsigned int m_indices;                 // +0x2C
    };
    static void OnCreateStaticData(SlRenderContext&, void*);  // 0x00469A20
    static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x00469CD0
};

void Water13Renderable_OnRegisterData(Water13Renderable** data);  // 0x00469D90
void Water13Renderable_OnUnregisterData();                          // 0x00469E10
void WaterScene_LockSimulationStreams(SlRenderContext& context, void** vertices, unsigned short** indices);  // 0x00469EC0
void WaterScene_UnlockSimulationStreams();                          // 0x00469F10
void WaterScene_DrawSimulationBatch(SlRenderContext& context, const WaterSimulationBatch* batch);  // 0x00469F70
void WaterScene_CreateTrailStreams(SlRenderContext& context);     // 0x0046A090
void WaterScene_DestroyTrailStreams();                              // 0x0046A240
void WaterScene_LockRenderStreams(SlRenderContext& context, void** vertices, unsigned short** indices);  // 0x0046A2B0
void WaterScene_UnlockRenderStreams();                              // 0x0046A300

template <class T>
class SlResPtr;
class SlVertexStream;
class SlIndexStream;
extern Water13Renderable_Platform::LodJobData* g_Water13Renderable_Quads;                             // 0x00E9A94C (Water13Renderable_Platform.cpp)
extern Water13Renderable_Platform::LodJobData** g_Water13Renderable_QuadIndices;                      // 0x00E9A950
extern Water13Renderable_Platform::SimulationJobData g_Water13Renderable_FillBlock;   // 0x00EC0570 (Water13Renderable_Platform.cpp)
extern SlResPtr<SlVertexStream> g_WaterScene_RenderVertices;                // 0x00EC0590
extern SlResPtr<SlIndexStream> g_WaterScene_RenderIndices;                  // 0x00EC0594
void WaterScene_DrawSimulation(WaterSimulationBatch* batch, unsigned int* indexCursor, void* vertices, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum, float depthRatio, unsigned int* vertexCursor, unsigned short* indices);
