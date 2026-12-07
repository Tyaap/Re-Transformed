#pragma once
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }
// Hand-written. One entry of a renderable's cell array: 0x50 bytes, the position. The same record is
// what the simulation coordinate visitor blends from a quad's corners, what a water test hands
// back and what a boat trail's cross-section points carry (the w of the centre the time, of the
// lighting the alpha). It is not aligned here (see SlVector4); holders align it.
struct Water13GridCell
{
	SlSimdMath::SlVector4 m_centre;       // +0x00 in the water's space
	SlSimdMath::SlVector4 m_normal;       // +0x10
	SlSimdMath::SlVector4 m_axis;         // +0x20 the second surface axis (the normal the first)
	SlSimdMath::SlVector4 m_position;     // +0x30 the simulation coordinate
	SlSimdMath::SlVector4 m_lighting;     // +0x40 from the GI volumes, or the lights
};

// The patch a quad draws: the cells at its corners and each corner's depth under the fill.
struct Water13QuadPatch
{
	unsigned short m_corners[4];            // +0x0 indices into the renderable's cells
	short m_neighbours[4];                  // +0x8 the quad across each edge, relative to this one (0: none)
	SlSimdMath::SlVector4 m_bounds;       // +0x10 the centre and (w) the radius
	SlSimdMath::SlVector4 m_axisU;        // +0x20 the cells' axes (their view z decides the diagonals)
	SlSimdMath::SlVector4 m_axisV;        // +0x30
	SlSimdMath::SlVector4 m_quadData;     // +0x40 copied to the vertex block
	SlSimdMath::SlVector4 m_cornerDepth;  // +0x50
	char m_unknown60[0x10];
};

// One vertex the grid fill writes (0x40 bytes).
struct Water13Vertex
{
	SlSimdMath::SlVector4 m_position;     // +0x00
	SlSimdMath::SlVector4 m_tangent;      // +0x10 (w from the normal axis)
	SlSimdMath::SlVector4 m_binormal;     // +0x20 (w from the second axis)
	SlSimdMath::SlVector4 m_lighting;     // +0x30
};
// The block the grid fill hands to the splashes is Water13Renderable_Platform::SimulationJobData
// (one shared copy): the positions, the bulges (later the slopes in x and z, the height in y).
