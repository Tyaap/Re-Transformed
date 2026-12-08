#pragma once
// The convex ray cast's simplex solver, a port of Bullet's btVoronoiSimplexSolver; SlBaryCentrics is Bullet's
// btSubSimplexClosestResult.
// Guessed: the member names (Bullet's), SlBaryCentrics' methods and the members past m_numVertices.
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

// a closest point on a simplex: the point, its barycentric coordinates and the vertices it needs
struct SlBaryCentrics
{
	SlBaryCentrics()
	{
		SetBarycentricCoordinates(0.0f, 0.0f, 0.0f, 0.0f);
		Reset();
	}

	// no vertex used, not degenerate
	void Reset()
	{
		m_usedVertices[0] = 0;
		m_usedVertices[1] = 0;
		m_usedVertices[2] = 0;
		m_usedVertices[3] = 0;
		m_degenerate = 0;
	}

	void SetBarycentricCoordinates(float a, float b, float c, float d)
	{
		m_barycentricCoords[0] = a;
		m_barycentricCoords[1] = b;
		m_barycentricCoords[2] = c;
		m_barycentricCoords[3] = d;
	}

	// every coordinate not negative
	int IsValid() const
	{
		return m_barycentricCoords[0] >= 0.0f && m_barycentricCoords[1] >= 0.0f &&
			m_barycentricCoords[2] >= 0.0f && m_barycentricCoords[3] >= 0.0f;
	}

	SlSimdMath::SlVector4 m_closestPointOnSimplex; // +0x00
	float m_barycentricCoords[4]; // +0x10
	int m_usedVertices[4]; // +0x20 the vertices (A to D) the point needs
	int m_degenerate; // +0x30 the tetrahedron was flat
};

// up to four vertices of the Minkowski difference (W = P - Q) and the closest point to the origin
class SlSimplex
{
public:
	int UpdateClosest();  // 0x0043BB00
	int ClosestPointPoint(SlBaryCentrics& result);  // 0x0043BD90
	int ClosestPointLine(SlBaryCentrics& result);  // 0x0043BDE0
	void ClosestPointTriangle(const SlSimdMath::SlVector4& p, const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b,
		const SlSimdMath::SlVector4& c, SlBaryCentrics& result);  // 0x0043BF20
	int ClosestPointTetrahedron(const SlSimdMath::SlVector4& p, const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b,
		const SlSimdMath::SlVector4& c, const SlSimdMath::SlVector4& d, SlBaryCentrics& result);  // 0x0043C310
	void UpdateUsedVertices(const SlBaryCentrics& result);  // 0x0043BA90

	// drops vertex index (the last takes its place)
	void RemoveVertex(unsigned int index)
	{
		--m_numVertices;
		SlSimdMath::SlVec(m_simplexVectorW[m_numVertices]).Store(m_simplexVectorW[index]);
		SlSimdMath::SlVec(m_simplexPointsP[m_numVertices]).Store(m_simplexPointsP[index]);
		SlSimdMath::SlVec(m_simplexPointsQ[m_numVertices]).Store(m_simplexPointsQ[index]);
	}

	SlSimdMath::SlVector4 m_simplexVectorW[4]; // +0x00 the difference's vertices
	SlSimdMath::SlVector4 m_simplexPointsP[4]; // +0x40 their points on the first shape
	SlSimdMath::SlVector4 m_simplexPointsQ[4]; // +0x80 and on the second
	SlSimdMath::SlVector4 m_cachedV; // +0xC0 the closest point of the difference
	SlSimdMath::SlVector4 m_cachedP1; // +0xD0 its point on the first shape
	SlSimdMath::SlVector4 m_cachedP2; // +0xE0 and on the second
	unsigned int m_numVertices; // +0xF0
};
