// The water properties visitor takes the quick path when the properties it fills have no flow,
// the full one otherwise.
#include "Water13SimulationProperties.h"
#include "Water13SplashTypes.h"
#include "SimulationCoordinateQuadVisitor.h"
#include "WaterPropertiesQuadVisitor.h"
#include <float.h>

#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "SimulationVisitor.h"
#include "SimulationGroupVisitor.h"
#include "Water13Quad.h"
#include "Water13Simulation.h"
#include <malloc.h>
#include <stdlib.h>
#include "WaterTrailTypes.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Water/Common/WaterNodes.h"
#include "Libraries/Water/Common/WaterTrail.h"

bool Water13Visitors::WaterPropertiesQuadVisitor::Visit()
{
	if (static_cast<WaterSurfaceProperties*>(m_pProperties)->m_noFlow != 0)
	{
		return VisitQuick();
	}
	return VisitFull();
}

Water13Visitors::SimulationVisitor::SimulationVisitor(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& depth, WaterSurfacePropertiesBase* properties, Water13Visitors::QuadVisitorBase* quad, unsigned int mask)
{
	using namespace SlSimdMath;
	SlVec(1.0e7f, 1.0e7f, 1.0e7f, 1.0e7f).Store(m_boundsMin);
	SlVec(-1.0e7f, -1.0e7f, -1.0e7f, -1.0e7f).Store(m_boundsMax);
	m_point = point;
	m_pQuadVisitor = quad;
	m_mask = mask;
	m_boundsMin = point;
	m_boundsMax = point;
	const SlVec below = SlVec(point) - SplatX(SlVec(depth)) * SlVec(g_SlVector4_YAxis);
	Min(SlVec(m_boundsMin), below).Store(m_boundsMin);
	Max(SlVec(m_boundsMax), below).Store(m_boundsMax);
	m_pQuadVisitor->m_depth = depth;
	m_pQuadVisitor->m_pProperties = properties;
}

// A group visitor does the same for several points at once: the points, their depths, the properties to fill,
// the quad visitor, a bit per point still to find, the mask and the bounds (starting empty) over
// every point and the point its depth below; the scratch size is room for the points in the
// simulation's space, aligned.

Water13Visitors::SimulationGroupVisitor::SimulationGroupVisitor(const SlSimdMath::SlVector4* points, const SlSimdMath::SlSimdFloat* depths, WaterSurfacePropertiesBase** properties, unsigned int count, Water13Visitors::QuadVisitorBase& quad, unsigned int mask)
{
	using namespace SlSimdMath;
	SlVec(_mm_set1_ps(1.0e7f)).Store(m_boundsMin);
	SlVec(_mm_set1_ps(-1.0e7f)).Store(m_boundsMax);
	m_pPoints = points;
	m_pDepths = depths;
	m_ppProperties = properties;
	m_pQuadVisitor = &quad;
	m_remaining = (1u << count) - 1;
	m_mask = mask;
	SlVec::Splat(1.0e7f).Store(m_boundsMin);
	SlVec::Splat(-1.0e7f).Store(m_boundsMax);
	for (unsigned int i = 0; i < count; ++i)
	{
		Min(SlVec(m_boundsMin), SlVec(points[i])).Store(m_boundsMin);
		Max(SlVec(m_boundsMax), SlVec(points[i])).Store(m_boundsMax);
		const SlVec below = SlVec(points[i]) - SplatX(SlVec(m_pDepths[i])) * SlVec(g_SlVector4_YAxis);
		Min(SlVec(m_boundsMin), below).Store(m_boundsMin);
		Max(SlVec(m_boundsMax), below).Store(m_boundsMax);
	}
	m_scratchSize = (count + 1) * 0x10;
}

void BlendQuadCorners(const Water13GridCell* a, const Water13GridCell* b, const Water13GridCell* c,
	const Water13GridCell* d, Water13GridCell* out, const SlSimdMath::SlVector4& weights)
{
	using namespace SlSimdMath;
	const SlVec w(weights);
	const SlVec wa = SplatX(w);
	(SlVec(a->m_centre) * wa).Store(out->m_centre);
	(SlVec(a->m_normal) * wa).Store(out->m_normal);
	(SlVec(a->m_axis) * wa).Store(out->m_axis);
	(SlVec(a->m_position) * wa).Store(out->m_position);
	(SlVec(a->m_lighting) * wa).Store(out->m_lighting);
	const SlVec wb = SplatY(w);
	(SlVec(b->m_centre) * wb + SlVec(out->m_centre)).Store(out->m_centre);
	(SlVec(b->m_normal) * wb + SlVec(out->m_normal)).Store(out->m_normal);
	(SlVec(b->m_axis) * wb + SlVec(out->m_axis)).Store(out->m_axis);
	(SlVec(b->m_position) * wb + SlVec(out->m_position)).Store(out->m_position);
	(SlVec(b->m_lighting) * wb + SlVec(out->m_lighting)).Store(out->m_lighting);
	const SlVec wc = SplatZ(w);
	(SlVec(c->m_centre) * wc + SlVec(out->m_centre)).Store(out->m_centre);
	(SlVec(c->m_normal) * wc + SlVec(out->m_normal)).Store(out->m_normal);
	(SlVec(c->m_axis) * wc + SlVec(out->m_axis)).Store(out->m_axis);
	(SlVec(c->m_position) * wc + SlVec(out->m_position)).Store(out->m_position);
	(SlVec(c->m_lighting) * wc + SlVec(out->m_lighting)).Store(out->m_lighting);
	const SlVec wd = SplatW(w);
	(SlVec(d->m_centre) * wd + SlVec(out->m_centre)).Store(out->m_centre);
	(SlVec(d->m_normal) * wd + SlVec(out->m_normal)).Store(out->m_normal);
	(SlVec(d->m_axis) * wd + SlVec(out->m_axis)).Store(out->m_axis);
	(SlVec(d->m_position) * wd + SlVec(out->m_position)).Store(out->m_position);
	(SlVec(d->m_lighting) * wd + SlVec(out->m_lighting)).Store(out->m_lighting);
}

namespace Water13Visitors {
// The tree walks' shared stack: one object in the original (Wii U Water13Visitors::sAABBTreeStack, 0x204 bytes,
// the count at +0x200; the type's and its functions' names are guessed: all inlined on both platforms. Used through
// member functions: the original keeps the dead m_count = 0 store, which the build drops when the address is never taken).
struct AABBTreeStack
{
	void Clear() { m_count = 0; }
	void Push(const Water13SimulationQuadNode* node) { m_nodes[m_count++] = node; }
	const Water13SimulationQuadNode* Pop() { const Water13SimulationQuadNode* const node = m_nodes[m_count - 1]; --m_count; return node; }
	bool IsEmpty() const { return m_count == 0; }

	const Water13SimulationQuadNode* m_nodes[0x80];
	int m_count;
};

AABBTreeStack sAABBTreeStack;                                               // 0x00EC0338

// The group visit's leaf quads, a ring (a local of 0x408 bytes on both platforms, the indices at +0x400 / +0x404 and
// the head re-read after every element store: one object; names guessed).
struct QuadRing
{
	int m_quads[0x100];
	unsigned int m_head;
	unsigned int m_tail;
};
}

// A simulation is visited when the visitor's bounds, in the simulation's space, meet its tree's
// root: the quad visitor takes the simulation and the point in its space, and the tree is walked
// (on a shared stack, the first child first) to every leaf whose bounds meet: a quad not hidden by
// the mask gets the point dropped onto its surface (w 1) and, when that is inside its edges (0.1
// of slack), goes to the quad visitor. True as soon as the quad visitor is satisfied.
bool Water13Visitors::SimulationVisitor::VisitSimulation(::Water13Simulation* simulation)
{
	using namespace SlSimdMath;
	const SlVec minZ = SplatZ(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
	const SlVec minY = SplatY(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r1);
	const SlVec minX = SplatX(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r0);
	const SlVec boundsMin = minX + minY + minZ;
	const SlVec maxZ = SplatZ(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
	const SlVec maxY = SplatY(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r1);
	const SlVec maxX = SplatX(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r0);
	const SlVec boundsMax = maxX + maxY + maxZ;
	const Water13SimulationQuadNode* const root = simulation->m_pQuadTree;
	if ((MoveMask(CmpLt(boundsMax, SlVec(root->m_min))) & 7) != 0 || (MoveMask(CmpLt(SlVec(root->m_max), boundsMin)) & 7) != 0)
	{
		return false;
	}
	m_pQuadVisitor->m_pSimulation = simulation;
	const SlVec pointZ = SplatZ(SlVec(m_point)) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
	const SlVec pointY = SplatY(SlVec(m_point)) * SlVec(simulation->m_inverseMatrix.r1);
	const SlVec pointX = SplatX(SlVec(m_point)) * SlVec(simulation->m_inverseMatrix.r0);
	(pointX + pointY + pointZ).Store(m_pQuadVisitor->m_localPoint);
	sAABBTreeStack.Clear();
	sAABBTreeStack.Push(simulation->m_pQuadTree);
	do
	{
		const Water13SimulationQuadNode* const node = sAABBTreeStack.Pop();
		if ((MoveMask(CmpLt(boundsMax, SlVec(node->m_min))) & 7) != 0 || (MoveMask(CmpLt(SlVec(node->m_max), boundsMin)) & 7) != 0)
		{
			continue;
		}
		if (node->m_children[0] != 0 || node->m_children[1] != 0)
		{
			if (node->m_children[1] != 0)
			{
				sAABBTreeStack.Push(node->m_children[1]);
			}
			if (node->m_children[0] != 0)
			{
				sAABBTreeStack.Push(node->m_children[0]);
			}
			continue;
		}
		m_pQuadVisitor->m_pQuad = &simulation->m_pQuads[node->m_quad];
		Water13Visitors::QuadVisitorBase* const visitor = m_pQuadVisitor;
		if ((visitor->m_pQuad->m_mask & m_mask) != 0)
		{
			continue;
		}
		const Water13SimulationQuad* const quad = visitor->m_pQuad;
		const SlVec local(visitor->m_localPoint);
		const SlVec plane(quad->m_plane);
		const SlVec height = SplatX(Dot4(plane, local) / SplatY(plane));
		(local - height * SlVec(g_SlVector4_YAxis)).Store(visitor->m_point);
		SetW(SlVec(visitor->m_point), SlVec(cOne)).Store(visitor->m_point);
		const SlVec point(m_pQuadVisitor->m_point);
		const SlVec d0 = Dot4(point, SlVec(quad->m_edges[0]));
		const SlVec d1 = Dot4(point, SlVec(quad->m_edges[1]));
		const SlVec d2 = Dot4(point, SlVec(quad->m_edges[2]));
		const SlVec d3 = Dot4(point, SlVec(quad->m_edges[3]));
		const SlVec inside = Make4(d0, d1, d2, d3) + SlVec::Splat(0.1f);
		if ((MoveMask(CmpLt(inside, SlVec(_mm_setzero_ps()))) & 0xF) != 0)
		{
			continue;
		}
		if (m_pQuadVisitor->Visit())
		{
			return true;
		}
	} while (!sAABBTreeStack.IsEmpty());
	return false;
}

// The group's visit: the leaf quads whose bounds meet the points' bounds (in the simulation's space)
// and that the mask allows go into a ring of 256; if any did, every point still to find is moved
// into the simulation's space (in aligned scratch on the stack), and for each quad in turn each of
// them dropped onto the quad's plane and, when inside its edges (less 0.1), handed to the quad
// visitor with its depth and properties; a point the visitor finds is done. True when all are.
bool Water13Visitors::SimulationGroupVisitor::VisitSimulation(::Water13Simulation* simulation)
{
	using namespace SlSimdMath;
	const SlVec minX = SplatX(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r0);
	const SlVec minY = SplatY(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r1);
	const SlVec minZ = SplatZ(SlVec(m_boundsMin)) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
	const SlVec boundsMin = minX + minY + minZ;
	const SlVec maxX = SplatX(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r0);
	const SlVec maxY = SplatY(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r1);
	const SlVec maxZ = SplatZ(SlVec(m_boundsMax)) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
	const SlVec boundsMax = maxX + maxY + maxZ;
	QuadRing ring;
	ring.m_head = 0;
	ring.m_tail = 0;
	sAABBTreeStack.Clear();
	sAABBTreeStack.Push(simulation->m_pQuadTree);
	do
	{
		const Water13SimulationQuadNode* const node = sAABBTreeStack.Pop();
		if ((MoveMask(CmpLt(boundsMax, SlVec(node->m_min))) & 7) != 0 || (MoveMask(CmpLt(SlVec(node->m_max), boundsMin)) & 7) != 0)
		{
			continue;
		}
		if (node->m_children[0] == 0 && node->m_children[1] == 0)
		{
			if ((simulation->m_pQuads[node->m_quad].m_mask & m_mask) == 0)
			{
				ring.m_quads[ring.m_head] = node->m_quad;
				unsigned int next = ring.m_head + 1;
				if (next == 0x100)
				{
					next = 0;
				}
				ring.m_head = next;
			}
			continue;
		}
		if (node->m_children[1] != 0)
		{
			sAABBTreeStack.Push(node->m_children[1]);
		}
		if (node->m_children[0] != 0)
		{
			sAABBTreeStack.Push(node->m_children[0]);
		}
	} while (!sAABBTreeStack.IsEmpty());
	if (ring.m_head == ring.m_tail)
	{
		return false;
	}

	m_pQuadVisitor->m_pSimulation = simulation;
	SlVector4* const local = reinterpret_cast<SlVector4*>((reinterpret_cast<unsigned int>(_alloca(m_scratchSize)) + 0xF) & ~0xFu);
	unsigned int index = 0;
	for (unsigned int bits = m_remaining; bits != 0; bits >>= 1, ++index)
	{
		if ((bits & 1) != 0)
		{
			const SlVec pointX = SplatX(SlVec(m_pPoints[index])) * SlVec(simulation->m_inverseMatrix.r0);
			const SlVec pointY = SplatY(SlVec(m_pPoints[index])) * SlVec(simulation->m_inverseMatrix.r1);
			const SlVec pointZ = SplatZ(SlVec(m_pPoints[index])) * SlVec(simulation->m_inverseMatrix.r2) + SlVec(simulation->m_inverseMatrix.r3);
			(pointX + pointY + pointZ).Store(local[index]);
		}
	}
	do
	{
		const int quadIndex = ring.m_quads[ring.m_tail];
		unsigned int next = ring.m_tail + 1;
		if (next == 0x100)
		{
			next = 0;
		}
		ring.m_tail = next;
		m_pQuadVisitor->m_pQuad = &simulation->m_pQuads[quadIndex];
		const Water13SimulationQuad* const quad = m_pQuadVisitor->m_pQuad;
		unsigned int bit = 1;
		unsigned int i = 0;
		for (unsigned int bits = m_remaining; bits != 0; bits >>= 1, ++i, bit = _rotl(bit, 1))
		{
			if ((bits & 1) == 0)
			{
				continue;
			}
			Water13Visitors::QuadVisitorBase* const visitor = m_pQuadVisitor;
			const SlVec point(local[i]);
			const SlVec plane(quad->m_plane);
			const SlVec height = SplatX(Dot4(plane, point) / SplatY(plane));
			(point - height * SlVec(g_SlVector4_YAxis)).Store(visitor->m_point);
			SetW(SlVec(m_pQuadVisitor->m_point), SlVec(cOne)).Store(m_pQuadVisitor->m_point);
			const SlVec dropped(m_pQuadVisitor->m_point);
			const SlVec d0 = Dot4(dropped, SlVec(quad->m_edges[0]));
			const SlVec d1 = Dot4(dropped, SlVec(quad->m_edges[1]));
			const SlVec d2 = Dot4(dropped, SlVec(quad->m_edges[2]));
			const SlVec d3 = Dot4(dropped, SlVec(quad->m_edges[3]));
			const SlVec inside = Make4(d0, d1, d2, d3) + SlVec::Splat(0.1f);
			if ((MoveMask(CmpLe(inside, SlVec(_mm_setzero_ps()))) & 0xF) != 0)
			{
				continue;
			}
			m_pQuadVisitor->m_localPoint = local[i];
			m_pQuadVisitor->m_depth = m_pDepths[i];
			m_pQuadVisitor->m_pProperties = m_ppProperties[i];
			if (m_pQuadVisitor->Visit())
			{
				m_remaining &= ~bit;
			}
		}
	} while (ring.m_head != ring.m_tail);
	return m_remaining == 0;
}

// 2^-22 (twice the float epsilon) in every lane

// The simulation coordinate visitor's (Visit) blend of its quad's four corner cells:
// each corner weighted by one lane of the weights, x for the first, w for the last.
bool Water13Visitors::SimulationCoordinateQuadVisitor::Visit()
{
	using namespace SlSimdMath;
	const Water13GridCell* const cells = m_pSimulation->m_pCells;
	const Water13SimulationQuad* const quad = m_pQuad;
	const SlVec point(m_point);
	const Water13GridCell* const a = &cells[quad->m_corners[0]];
	const SlVec toA = SlVec(a->m_centre) - point;
	const Water13GridCell* const b = &cells[quad->m_corners[1]];
	const SlVec toB = SlVec(b->m_centre) - point;
	const Water13GridCell* const c = &cells[quad->m_corners[2]];
	const Water13GridCell* const d = &cells[quad->m_corners[3]];
	const SlVec toD = SlVec(d->m_centre) - point;
	const SlVec toC = SlVec(c->m_centre) - point;

	// the directions to the corners and their distances
	const SlVec squaresD = toD * toD;
	const SlVec invD = SplatX(InvLength(Sum3(squaresD)));
	const SlVec dirD = invD * toD;
	const SlVec squaresC = toC * toC;
	const SlVec invC = SplatX(InvLength(Sum3(squaresC)));
	const SlVec dirC = invC * toC;
	const SlVec squaresB = toB * toB;
	const SlVec invB = SplatX(InvLength(Sum3(squaresB)));
	const SlVec dirB = invB * toB;
	const SlVec squaresA = toA * toA;
	const SlVec invA = SplatX(InvLength(Sum3(squaresA)));
	const SlVec dirA = invA * toA;
	const SlVec lengths = Make4(Sum3(squaresA) * invA, Sum3(squaresB) * invB, Sum3(squaresC) * invC, Sum3(squaresD) * invD);

	const SlVec epsilon(2.0f * FLT_EPSILON, 2.0f * FLT_EPSILON, 2.0f * FLT_EPSILON, 2.0f * FLT_EPSILON);
	const int onCorner = MoveMask(CmpLt(lengths, epsilon));
	if (onCorner != 0)
	{
		if ((onCorner & 1) != 0)
		{
			WaterQuad_Copy(&m_cell, a);
		}
		else if ((onCorner & 2) != 0)
		{
			WaterQuad_Copy(&m_cell, b);
		}
		else if ((onCorner & 4) != 0)
		{
			WaterQuad_Copy(&m_cell, c);
		}
		else if ((onCorner & 8) != 0)
		{
			WaterQuad_Copy(&m_cell, d);
		}
		return true;
	}

	// the cosines of the angles between neighbouring corners: a-b, b-c, c-d, d-a
	const SlVec cosines = Make4(Dot3(dirA, dirB), Dot3(dirC, dirB), Dot3(dirC, dirD), Dot3(dirD, dirA));
	const SlVec one = SlVec(g_SlVector4_One);
	const int onEdge = MoveMask(CmpLt(cosines, epsilon - one));
	if (onEdge != 0)
	{
		// each corner's share of the edge on to the next one
		const SlVec shares = lengths / (Swizzle<0x39>(lengths) + lengths);
		SlSimdMath::SlVector4 t;
		if ((onEdge & 1) != 0)
		{
			shares.Store(t);
			WaterTrailPoint_Lerp(&m_cell, a, b, &t);
		}
		else if ((onEdge & 2) != 0)
		{
			SplatY(shares).Store(t);
			WaterTrailPoint_Lerp(&m_cell, b, c, &t);
		}
		else if ((onEdge & 4) != 0)
		{
			SplatZ(shares).Store(t);
			WaterTrailPoint_Lerp(&m_cell, c, d, &t);
		}
		else if ((onEdge & 8) != 0)
		{
			SplatW(shares).Store(t);
			WaterTrailPoint_Lerp(&m_cell, d, a, &t);
		}
		return true;
	}

	// tan(angle / 2) = sqrt(1 - cos^2) / (1 + cos) for each neighbouring pair; a corner's weight
	// is the pair before it and the pair after it over its distance
	const SlVec cosine = Min(one, cosines);
	const SlVec tangents = SlVec(_mm_sqrt_ps((one - cosine * cosine).m)) / (cosine + one);
	const SlVec weights = (Swizzle<0x93>(tangents) + tangents) / lengths;
	const SlVec total = SplatW(weights) + (SplatZ(weights) + (SplatY(weights) + weights));
	SlSimdMath::SlVector4 normalised;
	(weights / SplatX(total)).Store(normalised);
	BlendQuadCorners(a, b, c, d, &m_cell, normalised);
	return true;
}

// The water properties visitor's quick visit (water without flow): the surface record at the
// point, then the surface height there - below the fill level by the record's rest depth, up by
// each splash's height at its simulation coordinate - along the quad's plane normal from the
// record's centre. A point further above the surface than the visitor's depth is not on it;
// otherwise the properties get the surface point and the plane normal in world space, the quad's
// flags and surface type, and are found; a water sample attached to them takes the record and
// the simulation.
bool Water13Visitors::WaterPropertiesQuadVisitor::VisitQuick()
{
	using namespace SlSimdMath;
	SimulationCoordinateQuadVisitor::Visit();
	const Water13SimulationProperties* const properties = m_pSimulation->m_pProperties;
	float fill = (properties->m_level + properties->m_fillSlope - m_cell.m_position.X()) / properties->m_fillSlope;
	const float clamped = fill < 0.0f ? 0.0f : (fill > 1.0f ? 1.0f : fill);
	const float empty = 1.0f - clamped;
	float height = -(empty * m_cell.m_position.W());
	for (const Water13Splash* splash = m_pSimulation->m_pSplashes; splash != 0; splash = splash->m_pNext)
	{
		height += splash->GetHeight(m_cell.m_position);
	}
	(SlVec::Splat(height) * SlVec(m_pQuad->m_plane) + SlVec(m_cell.m_centre)).Store(m_pProperties->m_surface);
	const float above = (SplatY(SlVec(m_localPoint)) - SplatY(SlVec(m_pProperties->m_surface))).X();
	if (above > SlVec(m_depth).X())   // the original goes on when equal or unordered (0x00465D6C)
	{
		return false;
	}

	const ::Water13Simulation* const simulation = m_pSimulation;
	WaterSurfacePropertiesBase* const surface = m_pProperties;
	const SlVec local(surface->m_surface);
	TransformPoint(local, simulation->m_matrix).Store(surface->m_surface);
	const SlVec plane(m_pQuad->m_plane);
	TransformNormal(plane, simulation->m_matrix).Store(m_pProperties->m_normal);
	m_pProperties->m_flags = m_pQuad->m_mask;
	m_pProperties->m_surfaceType = m_pQuad->m_surfaceType;
	m_pProperties->m_found = 1;
	::WaterSurfaceSample* const sample = m_pProperties->m_pSample;
	if (sample != 0)
	{
		sample->m_point.m_centre = m_cell.m_centre;
		sample->m_point.m_normal = m_cell.m_normal;
		sample->m_point.m_axis = m_cell.m_axis;
		sample->m_point.m_position = m_cell.m_position;
		sample->m_point.m_lighting = m_cell.m_lighting;
		sample->m_pSimulation = m_pSimulation;
	}
	return true;
}

// The full query: as the quick one, but the splashes push a whole displacement (height in y,
// slopes in x and z, a vertical speed in w), and on the surface the properties also get the
// flow - the simulation's flow speed along the quad's first and last edge planes (scaled by the
// quad when the simulation uses flow speed), plus the vertical speed along its plane normal -
// and the surface normal tilted by the slopes in the frame of the cell's axis and the plane
// normal, all taken into world space.
namespace
{
	struct __declspec(align(16)) WaterMask4
	{
		unsigned int u[4];
	};
	const WaterMask4 kWaterMaskXW = { { 0xFFFFFFFFu, 0u, 0u, 0xFFFFFFFFu } };
	const WaterMask4 kWaterMaskZW = { { 0u, 0u, 0xFFFFFFFFu, 0xFFFFFFFFu } };
	const SlSimdConst::Vec4 kWaterThree = { { 3.0f, 3.0f, 3.0f, 3.0f } };
}

extern const __declspec(align(16)) unsigned int g_SlVector4_MaskYW[4];   // 0x00AA33A0 (Water13CircularSplash.cpp)

bool Water13Visitors::WaterPropertiesQuadVisitor::VisitFull()
{
	using namespace SlSimdMath;
	const unsigned int kFlag_UseFlowSpeed = 2;
	SimulationCoordinateQuadVisitor::Visit();
	const Water13SimulationProperties* const properties = m_pSimulation->m_pProperties;
	float fill = (properties->m_level + properties->m_fillSlope - m_cell.m_position.X()) / properties->m_fillSlope;
	if (fill < 0.0f)
	{
		fill = 0.0f;
	}
	else if (fill > 1.0f)
	{
		fill = 1.0f;
	}
	SlVector4 displacement(-(SplatX(SlVec(_mm_set_ss(m_cell.m_position.W())) * SlVec(_mm_set_ss(1.0f - fill))) * SlVec(g_SlVector4_YAxis)));
	for (const Water13Splash* splash = m_pSimulation->m_pSplashes; splash != 0; splash = splash->m_pNext)
	{
		splash->Apply(m_cell.m_position, displacement);
	}
	(SplatX(SplatY(SlVec(displacement))) * SlVec(m_pQuad->m_plane) + SlVec(m_cell.m_centre)).Store(m_pProperties->m_surface);
	const float above = (SplatY(SlVec(m_localPoint)) - SplatY(SlVec(m_pProperties->m_surface))).X();
	if (above > SlVec(m_depth).X())   // the original goes on when equal or unordered (0x0046582F)
	{
		return false;
	}

	// the cell's frame: the plane normal, a tangent across the cell's axis, the binormal
	const SlVec normal = ClearW(SlVec(m_pQuad->m_plane));
	const SlVec tangent = Normalise3(Cross3(SlVec(m_cell.m_axis), normal));
	const SlVec binormal = Normalise3(Cross3(normal, tangent));
	// the slopes' normal in that frame
	const SlVec h = SlVec(displacement);
	const SlVec q = h * h + SlVec(g_SlVector4_One);
	const SlVec r = _mm_rsqrt_ps(q.m);
	const SlVec n = (ConstantAt(&kWaterThree) - r * q * r) * (SlVec(cHalf) * r);
	const SlVec slopes = SlVec(_mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0xE0>(SlVec(g_SlVector4_One)).m, Swizzle<0xE0>(h).m), ConstantAt(g_SlVector4_MaskYW).m), Swizzle<0xE0>(h).m)) * Swizzle<0xA0>(n);
	const SlVec along = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x10>(SlVec(g_SlVector4_Zero)).m, Swizzle<0x10>(slopes).m), ConstantAt(&kWaterMaskXW).m), Swizzle<0x10>(slopes).m);
	const SlVec across = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x0B>(SlVec(g_SlVector4_Zero)).m, Swizzle<0x0B>(slopes).m), ConstantAt(&kWaterMaskZW).m), Swizzle<0x0B>(slopes).m);
	const SlVec slopeNormal = Cross3(along, across);
	const SlVec side = Normalise3(Cross3(binormal, normal));
	const SlVec localNormal = SplatY(slopeNormal) * ClearW(normal) + SplatX(slopeNormal) * side + SplatZ(slopeNormal) * ClearW(binormal);

	const ::Water13Simulation* const simulation = m_pSimulation;
	WaterSurfacePropertiesBase* const surface = m_pProperties;
	const SlVec local(surface->m_surface);
	(SplatX(local) * SlVec(simulation->m_matrix.row[0]) + SplatY(local) * SlVec(simulation->m_matrix.row[1]) +
		(SplatZ(local) * SlVec(simulation->m_matrix.row[2]) + SlVec(simulation->m_matrix.row[3]))).Store(surface->m_surface);

	const float flowScale = m_pQuad->m_flowScale;
	float flowX = properties->m_physicsVelocityX;
	if ((properties->m_flags & kFlag_UseFlowSpeed) != 0)
	{
		flowX *= flowScale;
	}
	float flowZ = properties->m_physicsVelocityZ;
	if ((properties->m_flags & kFlag_UseFlowSpeed) != 0)
	{
		flowZ *= flowScale;
	}
	(SlVec::Splat(flowX) * SlVec(m_pQuad->m_edges[0])).Store(m_pProperties->m_flow);
	(SlVec::Splat(flowZ) * SlVec(m_pQuad->m_edges[3]) + SlVec(m_pProperties->m_flow)).Store(m_pProperties->m_flow);
	(SplatX(SplatW(SlVec(displacement))) * SlVec(m_pQuad->m_plane) + SlVec(m_pProperties->m_flow)).Store(m_pProperties->m_flow);
	const SlVec flow(m_pProperties->m_flow);
	TransformNormal(flow, simulation->m_matrix).Store(m_pProperties->m_flow);
	const SlVec plane(m_pQuad->m_plane);
	TransformNormal(plane, simulation->m_matrix).Store(m_pProperties->m_normal);
	TransformNormal(localNormal, simulation->m_matrix).Store(m_pProperties->m_surfaceNormal);
	m_pProperties->m_flags = m_pQuad->m_mask;
	m_pProperties->m_surfaceType = m_pQuad->m_surfaceType;
	m_pProperties->m_found = 1;
	::WaterSurfaceSample* const sample = m_pProperties->m_pSample;
	if (sample != 0)
	{
		sample->m_point.m_centre = m_cell.m_centre;
		sample->m_point.m_normal = m_cell.m_normal;
		sample->m_point.m_axis = m_cell.m_axis;
		sample->m_point.m_position = m_cell.m_position;
		sample->m_point.m_lighting = m_cell.m_lighting;
		sample->m_pSimulation = m_pSimulation;
	}
	return true;
}
