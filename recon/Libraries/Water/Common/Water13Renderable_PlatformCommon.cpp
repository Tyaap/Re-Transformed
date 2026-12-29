// The water renderable's grid on every platform: the visible quads picked, their vertices and
// indices built. Small helpers are written with ordinary arguments.
#include "Water13Renderable_PlatformCommon.h"
#include "ClassWaterCallback.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "Water13Renderable.h"
#include "Water13SplashTypes.h"
#include "WaterManager.h"
#include "SlSceneManager/Common/SlSceneManager.inl"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdTrig.h"
#include "Water13CircularSplash.h"
#include "Water13Quad.h"
#include "Water13SurfaceWaves.h"
#include "Water13TidalWave.h"
#include "WaterSceneTaskGuard.h"
#include "WaterSceneThread.h"
#include "WaterSimulationBatch.h"
#include "Water13FillTask.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "SlMaths/Common/SlVector4.h"
#include <math.h>
#include <new>
#include <stdlib.h>

float g_Water13Renderable_DetailScale = 1.0f;  // 0x00BC0A70 (1.0)
signed char g_Water13Quad_ForcedLevel = -1;  // 0x00BC0A74 (debug: every visible quad's level when not negative)
unsigned int g_Water13Quad_DebugOrder[4] = { 29u, 88u, 89u, 90u };  // 0x00BC0A78
bool g_Water13Quad_UseDebugOrder = false;  // 0x00BC0A88
float g_Water13Quad_MantissaScale = 8388608.0f;  // 0x00BC0A8C (2^23)
SlSimdMath::SlVector4 g_SlVector4_Origin(0.0f, 0.0f, 0.0f, 1.0f);  // 0x00AA27C0 (0, 0, 0, 1)

// the grid update's qsort order for the visible quads (pointers): the highest detail first
int Water13Quad_CompareDetail(const void* a, const void* b)
{
	const Water13Renderable_Platform::LodJobData* const first = *static_cast<const Water13Renderable_Platform::LodJobData* const*>(a);
	const Water13Renderable_Platform::LodJobData* const second = *static_cast<const Water13Renderable_Platform::LodJobData* const*>(b);
	if (first->m_detail < second->m_detail)
	{
		return 1;
	}
	if (first->m_detail > second->m_detail)
	{
		return -1;
	}
	return 0;
}

// where on the line from start to end (0 at start, 1 at end) the point nearest to point lies, in x
SlSimdMath::SlVector4 ParameterOfClosestPointOnLineToPoint(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end,
	const SlSimdMath::SlVector4& point)
{
	const SlSimdMath::SlVec line = SlSimdMath::SlVec(end) - SlSimdMath::SlVec(start);
	const SlSimdMath::SlVec lengthSq = SlSimdMath::Dot3(line, line);
	SlSimdMath::SlVector4 result;
	(SlSimdMath::Dot3(SlSimdMath::SlVec(point) - SlSimdMath::SlVec(start), line) / lengthSq).Store(result);
	return result;
}

// the point's barycentric coordinates in the triangle a, b, c: s along b - a and t along c - a
// (the point is a + s (b - a) + t (c - a)), in x
void BarycentricCoordinatesOfPoint(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c,
	const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& s, SlSimdMath::SlVector4& t)
{
	using SlSimdMath::SlVec;
	const SlVec edgeB = SlVec(b) - SlVec(a);
	const SlVec edgeC = SlVec(c) - SlVec(a);
	const SlVec toPoint = SlVec(point) - SlVec(a);
	const SlVec bb = SlSimdMath::Dot3(edgeB, edgeB);
	const SlVec cb = SlSimdMath::Dot3(edgeC, edgeB);
	const SlVec pb = SlSimdMath::Dot3(toPoint, edgeB);
	const SlVec cc = SlSimdMath::Dot3(edgeC, edgeC);
	const SlVec pc = SlSimdMath::Dot3(toPoint, edgeC);
	const SlVec invDenominator = SlSimdMath::Recip(cc * bb - cb * cb);
	((cc * pb - pc * cb) * invDenominator).Store(s);
	((pc * bb - pb * cb) * invDenominator).Store(t);
}

// the point of the triangle a, b, c nearest to point: inside, or on the nearest edge
void ClosestPointOnTriangleToPoint(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c,
	const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& closest)
{
	using SlSimdMath::SlVec;
	SlSimdMath::SlVector4 s;
	SlSimdMath::SlVector4 t;
	BarycentricCoordinatesOfPoint(a, b, c, point, s, t);
	const SlVec zero = _mm_set_ss(0.0f);
	const SlVec one = _mm_set_ss(1.0f);
	const SlVec sv = s;
	const SlVec tv = t;
	const SlVec sum = sv + tv;
	if (sv.X() >= zero.X() && tv.X() >= zero.X() && sv.X() <= one.X() && sum.X() <= one.X())
	{
		(SlSimdMath::SplatX(sv) * (SlVec(b) - SlVec(a)) + SlVec(a) + SlSimdMath::SplatX(tv) * (SlVec(c) - SlVec(a))).Store(closest);
		return;
	}
	if (sum.X() > one.X())
	{
		const SlVec edge = SlSimdMath::Min(SlSimdMath::Max(SlVec(ParameterOfClosestPointOnLineToPoint(b, c, point)), zero), one);
		(SlSimdMath::SplatX(edge) * (SlVec(c) - SlVec(b)) + SlVec(b)).Store(closest);
	}
	else if (sv.X() < zero.X())
	{
		const SlVec edge = SlSimdMath::Min(SlSimdMath::Max(SlVec(ParameterOfClosestPointOnLineToPoint(a, c, point)), zero), one);
		(SlSimdMath::SplatX(edge) * (SlVec(c) - SlVec(a)) + SlVec(a)).Store(closest);
	}
	else
	{
		const SlVec edge = SlSimdMath::Min(SlSimdMath::Max(SlVec(ParameterOfClosestPointOnLineToPoint(a, b, point)), zero), one);
		(SlSimdMath::SplatX(edge) * (SlVec(b) - SlVec(a)) + SlVec(a)).Store(closest);
	}
}

// the point of the quad a, b, c, d nearest to point: the nearer of its triangles' (a, b, c and a, c, d)
void ClosestPointOnQuadToPoint(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c,
	const SlSimdMath::SlVector4& d, const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& closest)
{
	using SlSimdMath::SlVec;
	SlSimdMath::SlVector4 first;
	SlSimdMath::SlVector4 second;
	ClosestPointOnTriangleToPoint(a, b, c, point, first);
	ClosestPointOnTriangleToPoint(a, c, d, point, second);
	const SlVec firstPoint = first;
	const SlVec secondPoint = second;
	if (SlSimdMath::Dot3(firstPoint - SlVec(point), firstPoint - SlVec(point)).X() <
		SlSimdMath::Dot3(secondPoint - SlVec(point), secondPoint - SlVec(point)).X())
	{
		firstPoint.Store(closest);
	}
	else
	{
		secondPoint.Store(closest);
	}
}

// The grid update for one renderable and view. Every quad of the renderable (in the debug order
// when that is on) is tested against the four frustum planes (its bounds' centre and radius). A
// visible quad joins the visible list: its detail is the view space distance to the nearest point
// of its corners' quad, and its level drops one step for each halving of the bounds' radius times
// detailScale over that distance (the float exponent), the mantissa giving the blend to the next
// level; then which way its diagonals run in view. Each quad hands its level and blend to the
// neighbour across each edge (a border edge keeps them on the opposite side). The visible quads
// are sorted, highest detail first, and sized; the highest detail quads are skipped until the
// totals fit the vertex and index budgets. The renderable keeps the last quad's detail.
void Water13Renderable_SelectQuads(Water13Renderable* renderable, float detailScale, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum,
	int maxLevel, unsigned int vertexBudget, unsigned int indexBudget, unsigned int* first, unsigned int* count,
	unsigned int* vertexTotal, unsigned int* indexTotal)
{
	using namespace SlSimdMath;
	*first = 0;
	*count = 0;
	for (unsigned int i = 0; i < renderable->m_quadCount; ++i)
	{
		unsigned int index = i;
		if (g_Water13Quad_UseDebugOrder)
		{
			index = g_Water13Quad_DebugOrder[i];
		}
		const Water13QuadPatch* const patch = &renderable->m_pPatches[index];
		Water13Renderable_Platform::LodJobData* const quad = &Water13Renderable_Platform::sm_pLodJobData[index];
		Water13Renderable_Platform::sm_pSortedLodJobData[*count] = quad;
		quad->m_pPatch = &renderable->m_pPatches[index];
		const SlVec bounds = patch->m_bounds;
		const SlVec distances = SplatW(bounds) + TransformPoint(bounds, frustum);
		const int inside = MoveMask(CmpLe(SlVec(g_SlVector4_Zero), distances));
		quad->m_level = 0xFF;
		if (inside == 0xF)
		{
			const Water13GridCell* const cells = renderable->m_pCells;
			SlVector4 corner0;
			SlVector4 corner1;
			SlVector4 corner2;
			SlVector4 corner3;
			SlVector4 closest;
			TransformPoint(SlVec(cells[patch->m_corners[0]].m_centre), worldView).Store(corner0);
			TransformPoint(SlVec(cells[patch->m_corners[1]].m_centre), worldView).Store(corner1);
			TransformPoint(SlVec(cells[patch->m_corners[2]].m_centre), worldView).Store(corner2);
			TransformPoint(SlVec(cells[patch->m_corners[3]].m_centre), worldView).Store(corner3);
			ClosestPointOnQuadToPoint(corner0, corner1, corner2, corner3, g_SlVector4_Origin, closest);
			const float distance = Sqrt(Sum3(SlVec(closest) * SlVec(closest))).X();
			quad->m_detail = distance;
			unsigned char level = static_cast<unsigned char>(maxLevel);
			if (distance == 0.0f)
			{
				quad->m_blend = 1.0f;
			}
			else
			{
				union
				{
					float f;
					unsigned int bits;
				} ratio;
				ratio.f = patch->m_bounds.W() * detailScale / distance;
				int steps = 0x7F - static_cast<int>((ratio.bits >> 23) & 0xFF);
				float blend;
				if (steps < 0)
				{
					blend = 1.0f;
				}
				else
				{
					const float fraction = static_cast<float>(ratio.bits & 0x7FFFFF) / g_Water13Quad_MantissaScale;
					blend = fraction < 0.0f ? 0.0f : (fraction > 1.0f ? 1.0f : fraction);
				}
				quad->m_blend = blend;
				if (steps < 0)
				{
					steps = 0;
				}
				else if (steps > maxLevel)
				{
					steps = maxLevel;
				}
				level = static_cast<unsigned char>(maxLevel - steps);
			}
			quad->m_level = level;
			if (g_Water13Quad_ForcedLevel >= 0)
			{
				quad->m_level = g_Water13Quad_ForcedLevel;
			}
			const SlVec zero = _mm_set_ss(0.0f);
			const SlVec axisU = TransformNormal(SlVec(patch->m_axisU), worldView);
			const SlVec axisV = TransformNormal(SlVec(patch->m_axisV), worldView);
			quad->m_mirrorX = !(axisU.Z() < zero.X());
			++*count;
			quad->m_mirrorY = !(axisV.Z() < zero.X());
		}
		if (patch->m_neighbours[0] != 0)
		{
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[0]].m_neighbourLevel[0] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[0]].m_neighbourBlend[0] = quad->m_blend;
		}
		else
		{
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourLevel[2] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourBlend[2] = quad->m_blend;
		}
		if (patch->m_neighbours[1] != 0)
		{
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[1]].m_neighbourLevel[1] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[1]].m_neighbourBlend[1] = quad->m_blend;
		}
		else
		{
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourLevel[3] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourBlend[3] = quad->m_blend;
		}
		if (patch->m_neighbours[2] != 0)
		{
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[2]].m_neighbourLevel[2] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[2]].m_neighbourBlend[2] = quad->m_blend;
		}
		else
		{
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourLevel[0] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourBlend[0] = quad->m_blend;
		}
		if (patch->m_neighbours[3] != 0)
		{
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[3]].m_neighbourLevel[3] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index + patch->m_neighbours[3]].m_neighbourBlend[3] = quad->m_blend;
		}
		else
		{
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourLevel[1] = quad->m_level;
			Water13Renderable_Platform::sm_pLodJobData[index].m_neighbourBlend[1] = quad->m_blend;
		}
	}
	if (*count == 0)
	{
		return;
	}
	qsort(Water13Renderable_Platform::sm_pSortedLodJobData, *count, sizeof(Water13Renderable_Platform::LodJobData*), Water13Quad_CompareDetail);
	const unsigned int visible = *count;
	if (visible != 0)
	{
		unsigned int vertices = *vertexTotal;
		unsigned int indices = *indexTotal;
		for (unsigned int i = 0; i < visible; ++i)
		{
			Water13Renderable_Platform::LodJobData* const quad = Water13Renderable_Platform::sm_pSortedLodJobData[i];
			const unsigned int cells = 1u << quad->m_level;
			quad->m_cells = cells;
			quad->m_vertices = (cells + 1) * (cells + 1);
			if (cells < 2)
			{
				quad->m_indices = 6;
			}
			else
			{
				quad->m_indices = (cells - 2) * (cells - 2) * 6;
				const unsigned char level = quad->m_level;
				if (quad->m_neighbourLevel[0] < level)
				{
					quad->m_indices += (((1 << (level - quad->m_neighbourLevel[0])) << quad->m_neighbourLevel[0]) - 2 + (1 << quad->m_neighbourLevel[0])) * 3;
				}
				else
				{
					quad->m_indices += (cells * 3 - 3) * 2;
				}
				if (quad->m_neighbourLevel[1] < level)
				{
					quad->m_indices += (((1 << (level - quad->m_neighbourLevel[1])) << quad->m_neighbourLevel[1]) - 2 + (1 << quad->m_neighbourLevel[1])) * 3;
				}
				else
				{
					quad->m_indices += (cells * 3 - 3) * 2;
				}
				if (quad->m_neighbourLevel[2] < level)
				{
					quad->m_indices += (((1 << (level - quad->m_neighbourLevel[2])) << quad->m_neighbourLevel[2]) - 2 + (1 << quad->m_neighbourLevel[2])) * 3;
				}
				else
				{
					quad->m_indices += (cells * 3 - 3) * 2;
				}
				if (quad->m_neighbourLevel[3] < level)
				{
					quad->m_indices += (((1 << (level - quad->m_neighbourLevel[3])) << quad->m_neighbourLevel[3]) - 2 + (1 << quad->m_neighbourLevel[3])) * 3;
				}
				else
				{
					quad->m_indices += (cells * 3 - 3) * 2;
				}
			}
			vertices += quad->m_vertices;
			indices += quad->m_indices;
		}
		*vertexTotal = vertices;
		*indexTotal = indices;
	}
	*first = 0;
	unsigned int excessVertices = *vertexTotal > vertexBudget ? *vertexTotal - vertexBudget : 0;
	unsigned int excessIndices = *indexTotal > indexBudget ? *indexTotal - indexBudget : 0;
	if (visible != 0)
	{
		do
		{
			if (excessIndices == 0 && excessVertices == 0)
			{
				break;
			}
			const Water13Renderable_Platform::LodJobData* const quad = Water13Renderable_Platform::sm_pSortedLodJobData[*first];
			const unsigned int quadVertices = quad->m_vertices;
			excessVertices = quadVertices < excessVertices ? excessVertices - quadVertices : 0;
			const unsigned int quadIndices = quad->m_indices;
			excessIndices = quadIndices < excessIndices ? excessIndices - quadIndices : 0;
			*vertexTotal -= quadVertices;
			*indexTotal -= quadIndices;
			++*first;
		} while (*first < *count);
	}
	renderable->m_sortDepth = static_cast<unsigned int>(Water13Renderable_Platform::sm_pSortedLodJobData[visible - 1]->m_detail);
}

// A corner cell scaled by how far its corner sits under the fill: y grows with it, w shrinks.
static SlSimdMath::SlVec Water13Quad_CornerValue(const SlSimdMath::SlVector4& cell, const SlSimdMath::SlVec& fill)
{
	using namespace SlSimdMath;
	return SlVec(cell) * (fill * (SlVec(cYAxis) - SlVec(cWAxis)) + (SlVec(cOne) - SlVec(cYAxis)));
}

// Bilinear positions over the quad's (cells + 1)^2 vertices; each normal is -w along y.
void Water13Quad_FillVertices(const Water13Renderable* renderable, Water13Renderable_Platform::SimulationJobData* out, const Water13Renderable_Platform::LodJobData* quad)
{
	using namespace SlSimdMath;
	const Water13QuadPatch* const patch = quad->m_pPatch;
	const Water13GridCell* const cells = renderable->m_pCells;
	// not in the original: a filling or draining level drawn at the frame's time, moved back from the newest physics
	// step's by its speed (as the waves are)
	const float rate = Water13Renderable_FillRate(renderable);
	SlVector4 top(SlVec(renderable->m_fillTop));
	if (rate != 0.0f)
	{
		const float back = rate * g_WaterSceneTask_StepBehind;
		top = SlVector4(SlVec(renderable->m_fillTop) - SlVec::Splat(back));
		++SeTickRate::g_statFillFrames;
	}
	const SlVec fill = Max(Min((SlVec(top) - SlVec(patch->m_cornerDepth)) * SlVec(renderable->m_fillInvSlope), SlVec(g_SlVector4_One)),
		SlVec(g_SlVector4_Zero));
	const SlVec corner0 = Water13Quad_CornerValue(cells[patch->m_corners[0]].m_position, SplatX(fill));
	const SlVec corner1 = Water13Quad_CornerValue(cells[patch->m_corners[1]].m_position, SplatY(fill));
	const SlVec corner2 = Water13Quad_CornerValue(cells[patch->m_corners[2]].m_position, SplatZ(fill));
	const SlVec corner3 = Water13Quad_CornerValue(cells[patch->m_corners[3]].m_position, SplatW(fill));

	const unsigned int side = quad->m_cells;
	const float step = 1.0f / static_cast<float>(side);
	unsigned int vertex = 0;
	float v = 0.0f;
	for (unsigned int row = 0; row != side + 1; ++row)
	{
		const SlVec from = (corner1 - corner2) * v + corner2;
		const SlVec to = (corner0 - corner3) * v + corner3;
		float u = 0.0f;
		for (unsigned int column = 0; column != quad->m_cells + 1; ++column)
		{
			out->m_pPositions[vertex] = ((to - from) * u + from).m;
			out->m_pBulges[vertex] = (-(SplatW(SlVec(out->m_pPositions[vertex])) * SlVec(g_SlVector4_YAxis))).m;
			++vertex;
			u += step;
		}
		v += step;
	}
}

// The full-detail vertices of a quad: the four corner cells' position, axes and lighting are blended bilinearly over
// the (cells + 1)^2 vertices (rows from corner 3 towards 0 and from 2 towards 1, then across). Each vertex's slopes (x
// and z of its normal record, the height in y) give two unit tangents in the cell's frame (the normal axis, the second
// axis and the frame's normal, their cross product); the position is raised along the normal axis by the height.
namespace
{
	struct __declspec(align(16)) Water13Mask4
	{
		unsigned int u[4];
	};
	const Water13Mask4 kMaskXZ = { { 0xFFFFFFFFu, 0u, 0xFFFFFFFFu, 0u } };
	const Water13Mask4 kMaskXW = { { 0xFFFFFFFFu, 0u, 0u, 0xFFFFFFFFu } };
	const Water13Mask4 kMaskZW = { { 0u, 0u, 0xFFFFFFFFu, 0xFFFFFFFFu } };
	const SlSimdConst::Vec4 kThree = { { 3.0f, 3.0f, 3.0f, 3.0f } };

	// the vector copied a float at a time.
	inline void CopyFloats(SlSimdMath::SlVector4& to, const SlSimdMath::SlVector4& from)
	{
		const SlSimdMath::SlVector4& f = from;
		to.X() = f.X();
		to.Y() = f.Y();
		to.Z() = f.Z();
		to.W() = f.W();
	}
}

void __fastcall Water13Quad_BuildVertices(Water13Vertex* vertices, const Water13Renderable* renderable, const Water13Renderable_Platform::SimulationJobData* block,
	const Water13Renderable_Platform::LodJobData* quad, const Water13QuadPatch* patch)
{
	using namespace SlSimdMath;
	const Water13GridCell* const cells = renderable->m_pCells;
	const Water13GridCell& c0 = cells[patch->m_corners[0]];
	const Water13GridCell& c1 = cells[patch->m_corners[1]];
	const Water13GridCell& c2 = cells[patch->m_corners[2]];
	const Water13GridCell& c3 = cells[patch->m_corners[3]];
	const SlVector4 one = SlVec(g_SlVector4_One);
	const SlVector4 maskXZ(ConstantAt(&kMaskXZ));
	const unsigned int side = quad->m_cells;
	const SlVector4 step(SlVec(_mm_set_ss(1.0f / static_cast<float>(side))));
	unsigned int vertex = 0;
	SlVector4 v(SlVec(_mm_set_ss(0.0f)));
	for (unsigned int row = side + 1; row != 0; --row)
	{
		const SlVec tv = SplatX(SlVec(v));
		const SlVec a20 = (SlVec(c0.m_axis) - SlVec(c3.m_axis)) * tv + SlVec(c3.m_axis);
		const SlVec a40 = (SlVec(c0.m_lighting) - SlVec(c3.m_lighting)) * tv + SlVec(c3.m_lighting);
		const SlVec b00 = (SlVec(c1.m_centre) - SlVec(c2.m_centre)) * tv + SlVec(c2.m_centre);
		const SlVec a00 = (SlVec(c0.m_centre) - SlVec(c3.m_centre)) * tv + SlVec(c3.m_centre);
		const SlVec a10 = (SlVec(c0.m_normal) - SlVec(c3.m_normal)) * tv + SlVec(c3.m_normal);
		const SlVec b10 = (SlVec(c1.m_normal) - SlVec(c2.m_normal)) * tv + SlVec(c2.m_normal);
		const SlVec b20 = (SlVec(c1.m_axis) - SlVec(c2.m_axis)) * tv + SlVec(c2.m_axis);
		const SlVec b40 = (SlVec(c1.m_lighting) - SlVec(c2.m_lighting)) * tv + SlVec(c2.m_lighting);
		v = SlVec(v) + SlVec(step);
		SlVector4 u(SlVec(_mm_set_ss(0.0f)));
		unsigned int count = quad->m_cells + 1;
		if (count == 0)
		{
			continue;
		}
		const SlVec d00 = a00 - b00;
		const SlVec d10 = a10 - b10;
		const SlVec d20 = a20 - b20;
		const SlVec d40 = a40 - b40;
		const __m128* heights = &block->m_pBulges[vertex];
		vertex += count;
		do
		{
			const SlVec tu = SplatX(SlVec(u));
			CopyFloats(vertices->m_lighting, SlVector4(d40 * tu + b40));
			const SlVec p10 = d10 * tu + b10;
			const SlVec p20 = d20 * tu + b20;
			const SlVec h(*heights);
			const SlVec q = h * h + SlVec(g_SlVector4_One);
			const SlVec r = _mm_rsqrt_ps(q.m);
			const SlVec n = (ConstantAt(&kThree) - r * q * r) * (r * SlVec(cHalf));
			const SlVec slopes = SlVec(_mm_xor_ps(_mm_and_ps(_mm_xor_ps(h.m, one.m), maskXZ.m), one.m)) * Swizzle<0xA0>(n);
			const SlVec along = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x10>(SlVec(g_SlVector4_Zero)).m, Swizzle<0x10>(slopes).m),
				ConstantAt(&kMaskXW).m), Swizzle<0x10>(slopes).m);
			const SlVec across = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x0B>(SlVec(cZero)).m, Swizzle<0x0B>(slopes).m), ConstantAt(&kMaskZW).m), Swizzle<0x0B>(slopes).m);
			const SlVec side2 = Cross3(along, across);
			const SlVec normal = Normalise3(Cross3(p20, p10));
			const SlVec axis = ClearW(p10);
			const SlVec axis2 = ClearW(p20);
			const SlVec frameNormal = ClearW(normal);
			const SlVec binormal = SplatY(along) * axis + SplatX(along) * frameNormal + SplatZ(along) * axis2;
			const SlVec tangent = SplatY(side2) * axis + SplatX(side2) * frameNormal + SplatZ(side2) * axis2;
			CopyFloats(vertices->m_tangent, SlVector4(SetW(tangent, p10)));
			CopyFloats(vertices->m_binormal, SlVector4(SetW(binormal, p20)));
			const SlVec p00 = d00 * tu + b00;
			CopyFloats(vertices->m_position, SlVector4(SplatX(SplatY(SlVec(*heights))) * SetW(p10, SlVec(one)) + p00));
			++vertices;
			++heights;
			u = SlVec(u) + SlVec(step);
		} while (--count != 0);
	}
}

// The vertices of a quad morphing towards the next level. Each vertex's slopes (x and z of its
// normal record) become unit (sin, cos) pairs in the positions array. While the quad's blend is
// below one the vertices the coarser level drops (an odd row or column) are pulled towards the
// mean of their two neighbours on the coarser grid (diagonal ones across the cell), in both arrays.
// Each edge is morphed the same way towards the neighbour's level: by the neighbour's blend when it
// is coarser, by the smaller blend when it is the same level, else by the quad's own; a coarser
// neighbour widens the step. The vertices are then built as the full-detail ones, but with the
// morphed slopes.
void __fastcall Water13Quad_BuildMorphedVertices(const Water13Renderable_Platform::LodJobData* quad, Water13Renderable_Platform::SimulationJobData* block, const Water13Renderable* renderable,
	Water13Vertex* vertices, const Water13QuadPatch* patch)
{
	using namespace SlSimdMath;
	const SlVector4 one = SlVec(g_SlVector4_One);
	for (unsigned int i = 0; i < block->m_count; ++i)
	{
		const SlVec h(block->m_pBulges[i]);
		const SlVec q = h * h + SlVec(g_SlVector4_One);
		const SlVec r = _mm_rsqrt_ps(q.m);
		const SlVec n = (ConstantAt(&kThree) - r * q * r) * (r * SlVec(cHalf));
		block->m_pPositions[i] = (SlVec(_mm_xor_ps(_mm_and_ps(_mm_xor_ps(h.m, one.m), ConstantAt(&kMaskXZ).m), one.m)) * Swizzle<0xA0>(n)).m;
	}

	const int cells = static_cast<int>(quad->m_cells);
	const int stride = cells + 1;
	if (quad->m_blend < 1.0f)
	{
		const SlVec keep = SlVec::Splat(quad->m_blend);
		const SlVec weight = (SlVec(g_SlVector4_One) - keep) * SlVec(cHalf);
		__m128* bulges = &block->m_pBulges[stride + 1];
		__m128* positions = &block->m_pPositions[stride + 1];
		for (int row = 1; row < cells; ++row)
		{
			for (int col = 1; col < cells; ++col)
			{
				if (((col | row) & 1) != 0)
				{
					const int offset = ((row & 1) != 0 ? stride : 0) - (((col & row & 1) * 2) & (col ^ row)) + (col & 1);
					*bulges = (SlVec(*bulges) * keep).m;
					*bulges = (SlVec(bulges[-offset]) * weight + SlVec(*bulges)).m;
					*bulges = (SlVec(bulges[offset]) * weight + SlVec(*bulges)).m;
					*positions = (SlVec(*positions) * keep).m;
					*positions = (SlVec(positions[-offset]) * weight + SlVec(*positions)).m;
					*positions = (SlVec(positions[offset]) * weight + SlVec(*positions)).m;
				}
				++bulges;
				++positions;
			}
			bulges += 2;
			positions += 2;
		}
	}

	int step[4] = { 1, stride, 1, stride };
	int start[4] = { 0, cells, cells * stride, 0 };
	for (unsigned int edge = 0; edge < 4; ++edge)
	{
		int finer = quad->m_level - quad->m_neighbourLevel[edge];
		float blend;
		if (finer > 0)
		{
			blend = quad->m_neighbourBlend[edge];
		}
		else if (finer != 0 || !(quad->m_neighbourBlend[edge] < quad->m_blend))
		{
			blend = quad->m_blend;
		}
		else
		{
			blend = quad->m_neighbourBlend[edge];
		}
		if (blend < 1.0f)
		{
			const SlVec keep = SlVec::Splat(blend);
			const SlVec weight = (SlVec(g_SlVector4_One) - keep) * SlVec(cHalf);
			if (finer <= 0)
			{
				finer = 0;
			}
			const int offset = step[edge] << finer;
			__m128* bulges = &block->m_pBulges[start[edge] + offset];
			__m128* positions = &block->m_pPositions[start[edge] + offset];
			for (int count = stride >> (finer + 1); count != 0; --count)
			{
				*bulges = (SlVec(*bulges) * keep).m;
				*bulges = (SlVec(bulges[-offset]) * weight + SlVec(*bulges)).m;
				*bulges = (SlVec(bulges[offset]) * weight + SlVec(*bulges)).m;
				*positions = (SlVec(*positions) * keep).m;
				*positions = (SlVec(positions[-offset]) * weight + SlVec(*positions)).m;
				*positions = (SlVec(positions[offset]) * weight + SlVec(*positions)).m;
				bulges += offset * 2;
				positions += offset * 2;
			}
		}
	}

	const Water13GridCell* const gridCells = renderable->m_pCells;
	const Water13GridCell& c0 = gridCells[patch->m_corners[0]];
	const Water13GridCell& c1 = gridCells[patch->m_corners[1]];
	const Water13GridCell& c2 = gridCells[patch->m_corners[2]];
	const Water13GridCell& c3 = gridCells[patch->m_corners[3]];
	const unsigned int side = quad->m_cells;
	const SlVector4 advance(SlVec(_mm_set_ss(1.0f / static_cast<float>(side))));
	unsigned int vertex = 0;
	SlVector4 v(SlVec(_mm_set_ss(0.0f)));
	for (unsigned int row = side + 1; row != 0; --row)
	{
		const SlVec tv = SplatX(SlVec(v));
		const SlVec a20 = (SlVec(c0.m_axis) - SlVec(c3.m_axis)) * tv + SlVec(c3.m_axis);
		const SlVec a40 = (SlVec(c0.m_lighting) - SlVec(c3.m_lighting)) * tv + SlVec(c3.m_lighting);
		const SlVec b00 = (SlVec(c1.m_centre) - SlVec(c2.m_centre)) * tv + SlVec(c2.m_centre);
		const SlVec a00 = (SlVec(c0.m_centre) - SlVec(c3.m_centre)) * tv + SlVec(c3.m_centre);
		const SlVec a10 = (SlVec(c0.m_normal) - SlVec(c3.m_normal)) * tv + SlVec(c3.m_normal);
		const SlVec b10 = (SlVec(c1.m_normal) - SlVec(c2.m_normal)) * tv + SlVec(c2.m_normal);
		const SlVec b20 = (SlVec(c1.m_axis) - SlVec(c2.m_axis)) * tv + SlVec(c2.m_axis);
		const SlVec b40 = (SlVec(c1.m_lighting) - SlVec(c2.m_lighting)) * tv + SlVec(c2.m_lighting);
		v = SlVec(v) + SlVec(advance);
		SlVector4 u(SlVec(_mm_set_ss(0.0f)));
		unsigned int count = quad->m_cells + 1;
		if (count == 0)
		{
			continue;
		}
		const SlVec d00 = a00 - b00;
		const SlVec d10 = a10 - b10;
		const SlVec d20 = a20 - b20;
		const SlVec d40 = a40 - b40;
		const __m128* heights = &block->m_pBulges[vertex];
		const __m128* slopeRecords = &block->m_pPositions[vertex];
		vertex += count;
		do
		{
			const SlVec tu = SplatX(SlVec(u));
			const SlVec p00 = d00 * tu + b00;
			const SlVec p10 = d10 * tu + b10;
			const SlVec p20 = d20 * tu + b20;
			const SlVec slopes(*slopeRecords);
			const SlVec along = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x10>(SlVec(cZero)).m, Swizzle<0x10>(slopes).m), ConstantAt(&kMaskXW).m), Swizzle<0x10>(slopes).m);
			const SlVec across = _mm_xor_ps(_mm_and_ps(_mm_xor_ps(Swizzle<0x0B>(SlVec(cZero)).m, Swizzle<0x0B>(slopes).m), ConstantAt(&kMaskZW).m), Swizzle<0x0B>(slopes).m);
			const SlVec side2 = Cross3(along, across);
			const SlVec normal = Normalise3(Cross3(p20, p10));
			CopyFloats(vertices->m_position, SlVector4(SplatX(SplatY(SlVec(*heights))) * SetW(p10, SlVec(one)) + p00));
			const SlVec axis = ClearW(p10);
			const SlVec axis2 = ClearW(p20);
			const SlVec frameNormal = ClearW(normal);
			const SlVec binormal = SplatY(along) * axis + SplatX(along) * frameNormal + SplatZ(along) * axis2;
			const SlVec tangent = SplatY(side2) * axis + SplatX(side2) * frameNormal + SplatZ(side2) * axis2;
			CopyFloats(vertices->m_tangent, SlVector4(SetW(tangent, p10)));
			CopyFloats(vertices->m_binormal, SlVector4(SetW(binormal, p20)));
			CopyFloats(vertices->m_lighting, SlVector4(d40 * tu + b40));
			++vertices;
			++heights;
			++slopeRecords;
			u = SlVec(u) + SlVec(advance);
		} while (--count != 0);
	}
}

// The indices of a quad: its inner cells as fans of eight triangles around every second vertex and
// its four edges stitched to the levels of the neighbours. An edge walks two lines of vertices: the
// inner one (m_inner) by single cells, the outer one (m_outer) by the neighbour's coarser cells.
struct CreateEdgeStripParams
{
	unsigned short m_inner;
	unsigned short m_outer;
	int m_innerStep;
	int m_outerStep;
	unsigned int m_cells;
	unsigned int m_levelsDown;  // the neighbour's level below the quad's
	unsigned int m_swapWinding;
};

void CreateEdgeStrip(const CreateEdgeStripParams& params, unsigned short*& cursor)
{
	const int innerStep = params.m_innerStep;
	const int outerStep = params.m_outerStep;
	int cells = params.m_cells;
	const unsigned int coarse = 1u << params.m_levelsDown;
	const unsigned int second = params.m_swapWinding != 0;
	unsigned int inner = params.m_inner;
	unsigned int outer = params.m_outer;
	const unsigned int third = params.m_swapWinding == 0;
	unsigned int phase = coarse - (coarse >> 1) + 1;
	if (params.m_levelsDown == 0)
	{
		phase = cells - 1;
		if (phase != 0)
		{
			do
			{
				*cursor = static_cast<unsigned short>(inner);
				if ((phase & 1) == 0)
				{
					cursor += 1;
					cursor[second] = static_cast<unsigned short>(outer);
					const unsigned short middle = static_cast<unsigned short>(inner + innerStep);
					cursor[third] = middle;
					cursor += 2;
					*cursor = middle;
					cursor += 1;
					cursor[second] = static_cast<unsigned short>(outer);
					inner += innerStep + innerStep;
					cursor[third] = static_cast<unsigned short>(inner);
				}
				else
				{
					cursor += 1;
					cursor[second] = static_cast<unsigned short>(outer);
					const unsigned short middle = static_cast<unsigned short>(outer + outerStep);
					cursor[third] = middle;
					cursor += 2;
					*cursor = static_cast<unsigned short>(inner);
					cursor += 1;
					cursor[second] = middle;
					outer += outerStep + outerStep;
					cursor[third] = static_cast<unsigned short>(outer);
				}
				cursor += 2;
				--phase;
			} while (phase != 0);
			return;
		}
	}
	else if (cells > 2)
	{
		for (cells -= 2; cells != 0; --cells)
		{
			if ((coarse & phase) != 0)
			{
				*cursor = static_cast<unsigned short>(inner);
				cursor += 1;
				cursor[second] = static_cast<unsigned short>(outer);
				outer += outerStep;
				cursor[third] = static_cast<unsigned short>(outer);
				cursor += 2;
				phase = 0;
			}
			*cursor = static_cast<unsigned short>(inner);
			cursor += 1;
			inner += innerStep;
			cursor[second] = static_cast<unsigned short>(outer);
			cursor[third] = static_cast<unsigned short>(inner);
			cursor += 2;
			++phase;
		}
	}
	if ((coarse & phase) != 0)
	{
		*cursor = static_cast<unsigned short>(inner);
		cursor += 1;
		cursor[second] = static_cast<unsigned short>(outer);
		cursor[third] = static_cast<unsigned short>(outer + outerStep);
		cursor += 2;
	}
}

void Water13Renderable_Platform::LodJobData::WriteIndexes(unsigned short* indices, unsigned int firstVertex) const
{
	const unsigned int cells = m_cells;
	if (cells == 1)
	{
		const unsigned short v = static_cast<unsigned short>(firstVertex);
		indices[0] = v + 3;
		indices[1] = v + 2;
		indices[2] = v;
		indices[3] = v + 3;
		indices[4] = v;
		indices[5] = v + 1;
		return;
	}

	const unsigned int rowStep = cells + 1;
	const int level = m_level;
	int down0 = level - m_neighbourLevel[0];
	down0 = down0 < 0 ? 0 : (down0 <= level ? down0 : level);
	int down1 = level - m_neighbourLevel[1];
	down1 = down1 < 0 ? 0 : (down1 <= level ? down1 : level);
	int down2 = level - m_neighbourLevel[2];
	down2 = down2 < 0 ? 0 : (down2 <= level ? down2 : level);
	int down3 = level - m_neighbourLevel[3];
	down3 = down3 < 0 ? 0 : (down3 <= level ? down3 : level);
	const unsigned int firstRowEnd = firstVertex + cells;
	const unsigned int secondRowEnd = firstVertex + cells * 2;
	const unsigned int lastRow = rowStep * cells + firstVertex;
	const unsigned int beforeLastRow = cells * cells + firstVertex;
	const unsigned int lastVertex = rowStep * rowStep - 1 + firstVertex;
	const unsigned int secondRowInner = firstRowEnd + 2;
	const unsigned int beforeLastRowInner = lastRow - 2;

	CreateEdgeStripParams strips[8];
	strips[0].m_inner = static_cast<unsigned short>(secondRowInner);
	strips[0].m_outer = static_cast<unsigned short>(firstVertex);
	strips[0].m_innerStep = 1;
	strips[0].m_outerStep = 1 << down0;
	strips[0].m_cells = cells;
	strips[0].m_levelsDown = down0;
	strips[0].m_swapWinding = 0;
	strips[1].m_inner = static_cast<unsigned short>(secondRowEnd);
	strips[1].m_outer = static_cast<unsigned short>(firstRowEnd);
	strips[1].m_innerStep = -1;
	strips[1].m_outerStep = -1 << down0;
	strips[1].m_cells = cells;
	strips[1].m_levelsDown = down0;
	strips[1].m_swapWinding = 1;
	strips[2].m_inner = static_cast<unsigned short>(beforeLastRow);
	strips[2].m_outer = static_cast<unsigned short>(lastRow);
	strips[2].m_innerStep = 1;
	strips[2].m_outerStep = 1 << down2;
	strips[2].m_cells = cells;
	strips[2].m_levelsDown = down2;
	strips[2].m_swapWinding = 1;
	strips[3].m_inner = static_cast<unsigned short>(beforeLastRowInner);
	strips[3].m_outer = static_cast<unsigned short>(lastVertex);
	strips[3].m_innerStep = -1;
	strips[3].m_outerStep = -1 << down2;
	strips[3].m_cells = cells;
	strips[3].m_levelsDown = down2;
	strips[3].m_swapWinding = 0;
	strips[4].m_inner = static_cast<unsigned short>(secondRowInner);
	strips[4].m_outer = static_cast<unsigned short>(firstVertex);
	strips[4].m_innerStep = rowStep;
	strips[4].m_outerStep = rowStep << down3;
	strips[4].m_cells = cells;
	strips[4].m_levelsDown = down3;
	strips[4].m_swapWinding = 1;
	strips[5].m_inner = static_cast<unsigned short>(beforeLastRow);
	strips[5].m_outer = static_cast<unsigned short>(lastRow);
	strips[5].m_innerStep = -static_cast<int>(rowStep);
	strips[5].m_outerStep = -static_cast<int>(rowStep << down3);
	strips[5].m_cells = cells;
	strips[5].m_levelsDown = down3;
	strips[5].m_swapWinding = 0;
	strips[6].m_inner = static_cast<unsigned short>(secondRowEnd);
	strips[6].m_outer = static_cast<unsigned short>(firstRowEnd);
	strips[6].m_innerStep = rowStep;
	strips[6].m_outerStep = rowStep << down1;
	strips[6].m_cells = cells;
	strips[6].m_levelsDown = down1;
	strips[6].m_swapWinding = 0;
	strips[7].m_inner = static_cast<unsigned short>(beforeLastRowInner);
	strips[7].m_outer = static_cast<unsigned short>(lastVertex);
	strips[7].m_innerStep = -static_cast<int>(rowStep);
	strips[7].m_outerStep = -static_cast<int>(rowStep << down1);
	strips[7].m_cells = cells;
	strips[7].m_levelsDown = down1;
	strips[7].m_swapWinding = 1;

	CreateEdgeStrip(strips[m_mirrorY * 2 + m_mirrorX], indices);
	CreateEdgeStrip(strips[4 + m_mirrorX * 2 + m_mirrorY], indices);

	if (cells > 2)
	{
		unsigned int swap = 0;
		int stepX;
		int startX;
		int rowTail;
		if (m_mirrorX == 0)
		{
			stepX = 1;
			startX = 2;
			rowTail = 3 - rowStep;
		}
		else
		{
			swap = 0xFFFFFFFF;
			rowTail = cells - 2;
			stepX = -1;
			startX = rowTail;
		}
		int stepY;
		int startY;
		if (m_mirrorY == 0)
		{
			startY = rowStep * 2;
			stepY = rowStep;
		}
		else
		{
			stepY = -static_cast<int>(rowStep);
			startY = (cells - 2) * rowStep;
			swap = ~swap;
		}
		const int nextRow = rowTail + stepY * 2;
		const unsigned int second = swap != 0;
		const unsigned int third = swap == 0;
		const unsigned int half = (cells - 2) >> 1;
		unsigned int centre = static_cast<unsigned short>(startX + startY + firstVertex);
		for (unsigned int row = half; row != 0; --row)
		{
			for (unsigned int column = half; column != 0; --column)
			{
				const unsigned short c = static_cast<unsigned short>(centre);
				const unsigned short w = static_cast<unsigned short>(centre - stepX);
				const unsigned short nw = static_cast<unsigned short>(w - stepY);
				const unsigned short n = static_cast<unsigned short>(centre - stepY);
				const unsigned short ne = static_cast<unsigned short>(n + stepX);
				const unsigned short e = static_cast<unsigned short>(centre + stepX);
				const unsigned short sw = static_cast<unsigned short>(w + stepY);
				const unsigned short s = static_cast<unsigned short>(centre + stepY);
				const unsigned short se = static_cast<unsigned short>(s + stepX);
				indices[0] = c;
				indices[second + 1] = nw;
				indices[third + 1] = n;
				indices[3] = c;
				indices[second + 4] = n;
				indices[third + 4] = ne;
				indices[6] = c;
				indices[second + 7] = w;
				indices[third + 7] = nw;
				indices[9] = c;
				indices[second + 10] = ne;
				indices[third + 10] = e;
				indices[12] = c;
				indices[second + 13] = sw;
				indices[third + 13] = w;
				indices[15] = c;
				indices[second + 16] = e;
				indices[third + 16] = se;
				indices[18] = c;
				indices[second + 19] = s;
				indices[third + 19] = sw;
				indices[21] = c;
				indices[second + 22] = se;
				indices[third + 22] = s;
				indices += 24;
				centre += stepX * 2;
			}
			centre += nextRow;
		}
	}

	CreateEdgeStrip(strips[2 + m_mirrorX - m_mirrorY * 2], indices);
	CreateEdgeStrip(strips[6 + m_mirrorY - m_mirrorX * 2], indices);
}

// The grid fill of one renderable and view: the visible quads are picked within what is left of
// the vertex (0x8000) and index (0x20000) budgets (not in the original: more with the extra
// level), at the detail scaled by the global scale. Each one in turn fills the shared block (its patch's cull sphere and its vertex count), lets every
// splash on the renderable bulge it, then builds its vertices (morphed towards the next level
// when it has more than one cell a side and the debug flag 2 is clear) and its indices after the
// ones before it. The counters are advanced by the totals the pick reports.
void WaterRenderable_Fill(Water13Renderable* renderable, const SlSimdMath::SlMatrix4& worldView, const SlSimdMath::SlMatrix4& frustum, float detail,
	unsigned int* vertexUsed, unsigned int* indexUsed, Water13Vertex* vertices, unsigned short* indices, unsigned int maxLevel)
{
	unsigned int first = 0;
	unsigned int count = 0;
	unsigned int vertexTotal = 0;
	unsigned int indexTotal = 0;
	// (a batch's indices have 16 bits)
	const unsigned int verticesLeft = Water13Renderable_Platform::GetMostVertices() - *vertexUsed;
	const unsigned int indicesLeft = Water13Renderable_Platform::GetMostIndices() - *indexUsed;
	const unsigned int vertexBudget = verticesLeft < 65536 ? verticesLeft : 65536;
	for (;;)
	{
		Water13Renderable_SelectQuads(renderable, g_Water13Renderable_DetailScale * detail, worldView, frustum, maxLevel, vertexBudget,
			indicesLeft, &first, &count, &vertexTotal, &indexTotal);
		// not in the original: with the extra level, a view too large for it goes without instead of losing its far quads
		if (first == 0 || Water13Renderable_Platform::s_maxLodDrop >= 0 || static_cast<int>(maxLevel) <= Water13Renderable_Platform::sm_iCurrentMaxLod)
		{
			break;
		}
		--maxLevel;
		vertexTotal = 0;
		indexTotal = 0;
	}
	if (first >= count)
	{
		return;
	}
	Water13Vertex* out = vertices + *vertexUsed;
	unsigned short* outIndices = indices + *indexUsed;
	unsigned int firstVertex = 0;
	for (unsigned int i = first; i < count; ++i)
	{
		const Water13Renderable_Platform::LodJobData* const quad = Water13Renderable_Platform::sm_pSortedLodJobData[i];
		const Water13QuadPatch* const patch = quad->m_pPatch;
		Water13Renderable_Platform::sm_tSimulationJobData.m_cullSphere = SlSimdMath::SlVec(patch->m_quadData).m;
		Water13Renderable_Platform::sm_tSimulationJobData.m_count = quad->m_vertices;
		Water13Quad_FillVertices(renderable, &Water13Renderable_Platform::sm_tSimulationJobData, quad);
		for (const Water13Splash* splash = renderable->m_pSplash; splash != 0; splash = splash->m_pNextRendered)
		{
			splash->Apply(Water13Renderable_Platform::sm_tSimulationJobData);
		}
		if (quad->m_cells > 1 && (renderable->m_debugFlags & Water13Renderable::kDebug_NoMorph) == 0)
		{
			Water13Quad_BuildMorphedVertices(quad, &Water13Renderable_Platform::sm_tSimulationJobData, renderable, out, patch);
		}
		else
		{
			Water13Quad_BuildVertices(out, renderable, &Water13Renderable_Platform::sm_tSimulationJobData, quad, patch);
		}
		quad->WriteIndexes(outIndices, firstVertex);
		firstVertex += quad->m_vertices;
		out += quad->m_vertices;
		outIndices += quad->m_indices;
	}
	*vertexUsed += vertexTotal;
	*indexUsed += indexTotal;
}
