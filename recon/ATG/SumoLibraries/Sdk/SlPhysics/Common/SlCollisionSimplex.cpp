// The convex ray cast's simplex solver, a port of Bullet's btVoronoiSimplexSolver: UpdateClosest
// finds the point of the simplex (one to four vertices of the Minkowski difference) nearest the
// origin, its points on the two shapes, and drops the vertices that point does not need. The
// closest-point result is a local of UpdateClosest (Bullet caches it in the solver).
// The names are the original's where it has them, Bullet's otherwise.
#include "SlCollisionSimplex.h"
#include <float.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

using SlSimdMath::SlVec;
using SlSimdMath::SlVector4;
using SlSimdMath::SlVector4;

static inline float Dot(const SlVec& a, const SlVec& b)
{
	return SlSimdMath::Dot3(a, b).X();
}

// which side of the plane a, b, c the point p lies against d: 1 the other side, 0 the same,
// -1 when d is (nearly) on the plane
int PointOutsideOfPlane(const SlVector4& p, const SlVector4& a, const SlVector4& b, const SlVector4& c, const SlVector4& d)
{
	const SlVec normal = SlSimdMath::Cross3(SlVec(b) - SlVec(a), SlVec(c) - SlVec(a));
	const float signp = Dot(SlVec(p) - SlVec(a), normal);
	const float signd = Dot(SlVec(d) - SlVec(a), normal);
	if (signd * signd < 1e-4f * 1e-4f)
	{
		return -1;
	}
	return signp * signd < 0.0f;
}

void SlSimplex::UpdateUsedVertices(const SlBaryCentrics& result)
{
	for (int i = 3; i >= 0; --i)
	{
		if (static_cast<unsigned int>(i) < m_numVertices && result.m_usedVertices[i] == 0)
		{
			RemoveVertex(i);
		}
	}
}

bool SlSimplex::UpdateClosest()
{
	SlBaryCentrics result;
	switch (m_numVertices)
	{
	case 1:
		return ClosestPointPoint(result);
	case 2:
		return ClosestPointLine(result);
	case 3:
	{
		const SlVector4 p = g_SlVector4_Zero;
		ClosestPointTriangle(p, m_simplexVectorW[0], m_simplexVectorW[1], m_simplexVectorW[2], result);
		m_cachedP1 = g_SlVector4_Zero;
		for (int i = 0; i < 3; ++i)
		{
			(SlVec(m_cachedP1) + SlVec::Splat(result.m_barycentricCoords[i]) * SlVec(m_simplexPointsP[i])).Store(m_cachedP1);
		}
		m_cachedP2 = g_SlVector4_Zero;
		for (int i = 0; i < 3; ++i)
		{
			(SlVec(m_cachedP2) + SlVec::Splat(result.m_barycentricCoords[i]) * SlVec(m_simplexPointsQ[i])).Store(m_cachedP2);
		}
		break;
	}
	case 4:
	{
		const SlVector4 p = g_SlVector4_Zero;
		if (!ClosestPointTetrahedron(p, m_simplexVectorW[0], m_simplexVectorW[1], m_simplexVectorW[2], m_simplexVectorW[3], result))
		{
			if (result.m_degenerate != 0)
			{
				return false;
			}
			// the origin is inside the tetrahedron
			m_cachedV = g_SlVector4_Zero;
			return true;
		}
		m_cachedP1 = g_SlVector4_Zero;
		for (int i = 0; i < 4; ++i)
		{
			(SlVec(m_cachedP1) + SlVec::Splat(result.m_barycentricCoords[i]) * SlVec(m_simplexPointsP[i])).Store(m_cachedP1);
		}
		m_cachedP2 = g_SlVector4_Zero;
		for (int i = 0; i < 4; ++i)
		{
			(SlVec(m_cachedP2) + SlVec::Splat(result.m_barycentricCoords[i]) * SlVec(m_simplexPointsQ[i])).Store(m_cachedP2);
		}
		break;
	}
	default:
		return false;
	}
	m_cachedV = m_cachedP1;
	(SlVec(m_cachedV) - SlVec(m_cachedP2)).Store(m_cachedV);
	UpdateUsedVertices(result);
	return result.IsValid();
}

bool SlSimplex::ClosestPointPoint(SlBaryCentrics& result)
{
	const SlVec p1 = SlVec(m_simplexPointsP[0]);
	const SlVec p2 = SlVec(m_simplexPointsQ[0]);
	p1.Store(m_cachedP1);
	p1.Store(m_cachedV);
	p2.Store(m_cachedP2);
	(SlVec(m_cachedV) - p2).Store(m_cachedV);
	result.SetBarycentricCoordinates(1.0f, 0.0f, 0.0f, 0.0f);
	return true;
}

bool SlSimplex::ClosestPointLine(SlBaryCentrics& result)
{
	const SlVec from = SlVec(m_simplexVectorW[0]) * SlSimdMath::SlVec(g_SlVector4_NegativeOne);
	const SlVec v = SlVec(m_simplexVectorW[1]) - SlVec(m_simplexVectorW[0]);
	float t = Dot(from, v);
	if (t > 0.0f)
	{
		const float dotVV = Dot(v, v);
		result.m_usedVertices[1] = 1;
		if (t < dotVV)
		{
			t /= dotVV;
			result.m_usedVertices[0] = 1;
		}
		else
		{
			t = 1.0f;
		}
	}
	else
	{
		t = 0.0f;
		result.m_usedVertices[0] = 1;
	}
	m_cachedP1 = m_simplexPointsP[0];
	(SlVec::Splat(t) * (SlVec(m_simplexPointsP[1]) - SlVec(m_simplexPointsP[0])) + SlVec(m_cachedP1)).Store(m_cachedP1);
	m_cachedP2 = m_simplexPointsQ[0];
	(SlVec::Splat(t) * (SlVec(m_simplexPointsQ[1]) - SlVec(m_simplexPointsQ[0])) + SlVec(m_cachedP2)).Store(m_cachedP2);
	result.SetBarycentricCoordinates(1.0f - t, t, 0.0f, 0.0f);
	UpdateUsedVertices(result);
	return result.IsValid();
}

void SlSimplex::ClosestPointTriangle(const SlVector4& p, const SlVector4& a, const SlVector4& b, const SlVector4& c, SlBaryCentrics& result)
{
	result.Reset();

	const SlVec ab = SlVec(b) - SlVec(a);
	const SlVec ac = SlVec(c) - SlVec(a);
	const SlVec ap = SlVec(p) - SlVec(a);
	const float d1 = Dot(ab, ap);
	const float d2 = Dot(ac, ap);
	if (d1 <= 0.0f && d2 <= 0.0f)
	{
		result.m_closestPointOnSimplex = SlVec(a);
		result.m_usedVertices[0] = 1;
		result.SetBarycentricCoordinates(1.0f, 0.0f, 0.0f, 0.0f);
		return;
	}

	const SlVec bp = SlVec(p) - SlVec(b);
	const float d3 = Dot(ab, bp);
	const float d4 = Dot(ac, bp);
	if (d3 >= 0.0f && d4 <= d3)
	{
		result.m_closestPointOnSimplex = SlVec(b);
		result.m_usedVertices[1] = 1;
		result.SetBarycentricCoordinates(0.0f, 1.0f, 0.0f, 0.0f);
		return;
	}

	const float vc = d1 * d4 - d3 * d2;
	if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
	{
		const float v = d1 / (d1 - d3);
		result.m_closestPointOnSimplex = SlVec::Splat(v) * ab + SlVec(a);
		result.m_usedVertices[0] = 1;
		result.m_usedVertices[1] = 1;
		result.SetBarycentricCoordinates(1.0f - v, v, 0.0f, 0.0f);
		return;
	}

	const SlVec cp = SlVec(p) - SlVec(c);
	const float d5 = Dot(ab, cp);
	const float d6 = Dot(ac, cp);
	if (d6 >= 0.0f && d5 <= d6)
	{
		result.m_closestPointOnSimplex = SlVec(c);
		result.m_usedVertices[2] = 1;
		result.SetBarycentricCoordinates(0.0f, 0.0f, 1.0f, 0.0f);
		return;
	}

	const float vb = d5 * d2 - d1 * d6;
	if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
	{
		const float w = d2 / (d2 - d6);
		result.m_closestPointOnSimplex = SlVec::Splat(w) * ac + SlVec(a);
		result.m_usedVertices[0] = 1;
		result.m_usedVertices[2] = 1;
		result.SetBarycentricCoordinates(1.0f - w, 0.0f, w, 0.0f);
		return;
	}

	const float va = d3 * d6 - d5 * d4;
	if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
	{
		const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
		result.m_closestPointOnSimplex = SlVec::Splat(w) * (SlVec(c) - SlVec(b)) + SlVec(b);
		result.m_usedVertices[1] = 1;
		result.m_usedVertices[2] = 1;
		result.SetBarycentricCoordinates(0.0f, 1.0f - w, w, 0.0f);
		return;
	}

	// inside the face
	const float denom = 1.0f / (va + vb + vc);
	const float v = vb * denom;
	const float w = vc * denom;
	result.m_closestPointOnSimplex = SlVec::Splat(v) * ab + SlVec(a) + SlVec::Splat(w) * ac;
	result.m_usedVertices[0] = 1;
	result.m_usedVertices[1] = 1;
	result.m_usedVertices[2] = 1;
	result.SetBarycentricCoordinates(1.0f - v - w, v, w, 0.0f);
}

bool SlSimplex::ClosestPointTetrahedron(const SlVector4& p, const SlVector4& a, const SlVector4& b, const SlVector4& c, const SlVector4& d, SlBaryCentrics& result)
{
	SlBaryCentrics tempResult;

	result.m_closestPointOnSimplex = SlVec(p);
	result.Reset();
	result.m_usedVertices[0] = 1;
	result.m_usedVertices[1] = 1;
	result.m_usedVertices[2] = 1;
	result.m_usedVertices[3] = 1;

	const int pointOutsideABC = PointOutsideOfPlane(p, a, b, c, d);
	const int pointOutsideACD = PointOutsideOfPlane(p, a, c, d, b);
	const int pointOutsideADB = PointOutsideOfPlane(p, a, d, b, c);
	const int pointOutsideBDC = PointOutsideOfPlane(p, b, d, c, a);
	if (pointOutsideABC < 0 || pointOutsideACD < 0 || pointOutsideADB < 0 || pointOutsideBDC < 0)
	{
		result.m_degenerate = 1;
		return false;
	}
	if (pointOutsideABC == 0 && pointOutsideACD == 0 && pointOutsideADB == 0 && pointOutsideBDC == 0)
	{
		return false;
	}

	float bestSqDist = FLT_MAX;
	if (pointOutsideABC != 0)
	{
		ClosestPointTriangle(p, a, b, c, tempResult);
		const SlVec q = SlVec(tempResult.m_closestPointOnSimplex);
		const float sqDist = Dot(q - SlVec(p), q - SlVec(p));
		if (sqDist < bestSqDist)
		{
			bestSqDist = sqDist;
			result.m_closestPointOnSimplex = q;
			result.Reset();
			result.m_usedVertices[0] = tempResult.m_usedVertices[0];
			result.m_usedVertices[1] = tempResult.m_usedVertices[1];
			result.m_usedVertices[2] = tempResult.m_usedVertices[2];
			result.SetBarycentricCoordinates(tempResult.m_barycentricCoords[0], tempResult.m_barycentricCoords[1], tempResult.m_barycentricCoords[2], 0.0f);
		}
	}
	if (pointOutsideACD != 0)
	{
		ClosestPointTriangle(p, a, c, d, tempResult);
		const SlVec q = SlVec(tempResult.m_closestPointOnSimplex);
		const float sqDist = Dot(q - SlVec(p), q - SlVec(p));
		if (sqDist < bestSqDist)
		{
			bestSqDist = sqDist;
			result.m_closestPointOnSimplex = q;
			result.Reset();
			result.m_usedVertices[0] = tempResult.m_usedVertices[0];
			result.m_usedVertices[2] = tempResult.m_usedVertices[1];
			result.m_usedVertices[3] = tempResult.m_usedVertices[2];
			result.SetBarycentricCoordinates(tempResult.m_barycentricCoords[0], 0.0f, tempResult.m_barycentricCoords[1], tempResult.m_barycentricCoords[2]);
		}
	}
	if (pointOutsideADB != 0)
	{
		ClosestPointTriangle(p, a, d, b, tempResult);
		const SlVec q = SlVec(tempResult.m_closestPointOnSimplex);
		const float sqDist = Dot(q - SlVec(p), q - SlVec(p));
		if (sqDist < bestSqDist)
		{
			bestSqDist = sqDist;
			result.m_closestPointOnSimplex = q;
			result.Reset();
			result.m_usedVertices[0] = tempResult.m_usedVertices[0];
			result.m_usedVertices[1] = tempResult.m_usedVertices[2];
			result.m_usedVertices[3] = tempResult.m_usedVertices[1];
			result.SetBarycentricCoordinates(tempResult.m_barycentricCoords[0], tempResult.m_barycentricCoords[2], 0.0f, tempResult.m_barycentricCoords[1]);
		}
	}
	if (pointOutsideBDC != 0)
	{
		ClosestPointTriangle(p, b, d, c, tempResult);
		const SlVec q = SlVec(tempResult.m_closestPointOnSimplex);
		const float sqDist = Dot(q - SlVec(p), q - SlVec(p));
		if (sqDist < bestSqDist)
		{
			result.m_closestPointOnSimplex = q;
			result.Reset();
			result.m_usedVertices[1] = tempResult.m_usedVertices[0];
			result.m_usedVertices[2] = tempResult.m_usedVertices[2];
			result.m_usedVertices[3] = tempResult.m_usedVertices[1];
			result.SetBarycentricCoordinates(0.0f, tempResult.m_barycentricCoords[0], tempResult.m_barycentricCoords[2], tempResult.m_barycentricCoords[1]);
		}
	}
	return true;
}
