#pragma once

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class Water13Renderable;
struct Water13Vertex;

void WaterRenderable_Fill(Water13Renderable* renderable, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum, float detail, unsigned int* vertexUsed, unsigned int* indexUsed, Water13Vertex* vertices, unsigned short* indices, unsigned int maxLevel);
