#pragma once
// Hand-written: the part of the shared water streams a simulation or a renderable filled this
// frame, written by the water scene thread and read when it is drawn. Known from the thread's draw
// helpers. Guessed: the names. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>

class Water13Simulation;
class Water13Renderable;
class Water13Renderable;

struct WaterSimulationBatch
{
	Water13Renderable* m_pData;           // +0x00 the renderable itself
	unsigned int m_vertexCount;             // +0x04
	unsigned int m_indexCount;              // +0x08
	unsigned int m_firstIndex;              // +0x0C
	unsigned int m_firstVertex;             // +0x10
};
