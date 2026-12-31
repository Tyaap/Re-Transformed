#pragma once
#include "SlMaths/Common/SlVector4.h"

class SlRenderContext;
class WaterTrail;
struct Water13GridCell;
struct WaterTrailVertex;

void WaterTrail_Render(SlRenderContext& context, WaterTrail* trail, unsigned int pass);  // 0x00463DE0
void WaterTrail_BuildMesh(WaterTrail* trail, unsigned int* vertexCursor, unsigned int* indexCursor, WaterTrailVertex* vertices, unsigned short* indices);  // 0x004634F0

template <class T>
class SlResPtr;
class SlVertexDeclaration;
void WaterQuad_Copy(Water13GridCell* destination, const Water13GridCell* source);
