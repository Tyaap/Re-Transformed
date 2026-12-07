#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }
// Hand-written: a water simulation's quads and the bounding tree over them, as the simulation
// visitor (Water13Visitors::SimulationVisitor::VisitSimulation) reads them.
// Known: the offsets and the stride that function uses. Guessed: the names. Not verified against
// the running game.

// One quad of the simulation (0x90 bytes, the array at Water13Simulation +0x9C).
struct Water13SimulationQuad
{
	SlSimdMath::SlVector4 m_edges[4];     // +0x00 the four edge planes (a point inside is not behind any)
	char m_unknown40[0x20];
	SlSimdMath::SlVector4 m_plane;        // +0x60 the surface plane (y the up component)
	unsigned int m_corners[4];              // +0x70 the cells at its corners (indices into the simulation's cells)
	unsigned int m_mask;                    // +0x80 the simulation masks it is hidden from (also the properties' flags)
	unsigned int m_surfaceType;             // +0x84 handed to the surface properties found on it
	char m_unknown88[0x4];
	float m_flowScale;                      // +0x8C scales the simulation's flow speed when it is used (Use_Flow_Speed)
};

// One node of the bounding tree over the quads (the root at Water13Simulation +0xA0): a leaf has
// no children and names its quad.
struct Water13SimulationQuadNode
{
	SlSimdMath::SlVector4 m_min;              // +0x00 in the simulation's space
	SlSimdMath::SlVector4 m_max;              // +0x10
	unsigned int m_quad;                        // +0x20 the leaf's quad
	const Water13SimulationQuadNode* m_children[2]; // +0x24
};
