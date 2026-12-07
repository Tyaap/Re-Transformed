#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlRenderContext;
class WaterTrail;
struct Water13GridCell;
struct WaterTrailVertex;

void WaterTrail_Render(SlRenderContext& context, ::WaterTrail* trail, unsigned int pass);  // 0x00463DE0
void WaterTrail_Fill(::WaterTrail* trail, unsigned int* vertexCursor, unsigned int* indexCursor, WaterTrailVertex* vertices, unsigned short* indices);  // 0x004634F0

template <class T>
class SlResPtr;
class SlVertexDeclaration;
extern SlSimdMath::SlVector4 g_Water_RenderTime;                   // 0x00EC00A0
extern SlResPtr<SlVertexDeclaration> g_WaterTrail_VertexDeclaration;   // 0x00EC009C (WaterTrail.cpp)
void WaterQuad_Copy(Water13GridCell* destination, const Water13GridCell* source);
