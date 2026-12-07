// A triangle against a box (either way round): Akenine-Moller's triangle/box overlap test in the
// box's space (the triangle's bounds against the box, the triangle's plane against the box, then
// the nine edge axes). An overlap test reports the overlap; an update hands the pair on to the
// convex pair's algorithm for the depth.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

// whether the plane through vertex with this normal passes through the box of these half
// extents at the origin
static int PlaneBoxOverlap(const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& halfExtents, const SlSimdMath::SlVector4& vertex)
{
	using SlSimdMath::SlVec;
	const SlVec n(normal);
	const SlVec sign = SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::CmpLe(n, SlSimdMath::SlVec(g_SlVector4_Zero)),
		SlSimdMath::Xor(SlSimdMath::SlVec(SlSimdMath::cOne), SlSimdMath::SlVec(SlSimdMath::cMinusOne))),
		SlSimdMath::SlVec(SlSimdMath::cOne));
	const SlVec corner = sign * SlVec(halfExtents);
	const SlVec low = SlSimdMath::SlVec(SlSimdMath::cMinusOne) * corner - SlVec(vertex);
	const SlVec high = corner - SlVec(vertex);
	if (!(SlSimdMath::Dot3(low, n).X() <= 0.0f))   // (no overlap when unordered)
	{
		return 0;
	}
	return SlSimdMath::Dot3(high, n).X() >= 0.0f;
}

int SlCollisionAlgorithmTriangleBox::TriBoxOverlap(const SlCollShapeBox* box, const SlCollShapeTriangle* triangle, const SlSimdMath::SlMatrix4& toBox) const
{
	using SlSimdMath::SlVec;
	using SlSimdMath::SlVector4;
	const SlSimdMath::SlMat transform(toBox);
	const SlVector4 v0 = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[0]), transform);
	const SlVector4 v1 = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[1]), transform);
	const SlVector4 v2 = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[2]), transform);

	// the triangle's bounds against the box
	if ((SlSimdMath::MoveMask(SlSimdMath::CmpLt(SlSimdMath::Max(SlSimdMath::Max(SlSimdMath::SlVec(v0), SlSimdMath::SlVec(v1)), SlSimdMath::SlVec(v2)),
		SlVec(box->m_localBounds.m_min))) & 7) != 0)
	{
		return 0;
	}
	if ((SlSimdMath::MoveMask(SlSimdMath::CmpLt(SlVec(box->m_localBounds.m_max),
		SlSimdMath::Min(SlSimdMath::Min(SlSimdMath::SlVec(v0), SlSimdMath::SlVec(v1)), SlSimdMath::SlVec(v2)))) & 7) != 0)
	{
		return 0;
	}

	// the triangle's plane against the box
	const SlVector4 e0 = SlVec(v1) - SlVec(v0);
	const SlVector4 e1 = SlVec(v2) - SlVec(v1);
	const SlVector4 e2 = SlVec(v0) - SlVec(v2);
	const SlVector4 normal = SlSimdMath::Cross3(SlVec(e0), SlVec(e1));
	const SlSimdMath::SlVector4& halfExtents = box->m_halfExtents;
	if (!PlaneBoxOverlap(normal, halfExtents, v0))
	{
		return 0;
	}

	// the nine axes across the triangle's edges and the box's
	const float hx = halfExtents.X();
	const float hy = halfExtents.Y();
	const float hz = halfExtents.Z();
	float p0;
	float p1;
	float p2;
	float minimum;
	float maximum;
	float radius;

	SlVector4 fe = SlSimdMath::Abs(SlVec(e0));
	// X01 (e0.z, e0.y)
	p0 = e0.Z() * v0.Y() - e0.Y() * v0.Z();
	p2 = e0.Z() * v2.Y() - e0.Y() * v2.Z();
	if (p0 < p2) { minimum = p0; maximum = p2; }
	else { minimum = p2; maximum = p0; }
	radius = fe.Z() * hy + fe.Y() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Y02 (e0.z, e0.x)
	p0 = -e0.Z() * v0.X() + e0.X() * v0.Z();
	p2 = -e0.Z() * v2.X() + e0.X() * v2.Z();
	if (p0 < p2) { minimum = p0; maximum = p2; }
	else { minimum = p2; maximum = p0; }
	radius = fe.Z() * hx + fe.X() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Z12 (e0.y, e0.x)
	p1 = e0.Y() * v1.X() - e0.X() * v1.Y();
	p2 = e0.Y() * v2.X() - e0.X() * v2.Y();
	if (p2 < p1) { minimum = p2; maximum = p1; }
	else { minimum = p1; maximum = p2; }
	radius = fe.Y() * hx + fe.X() * hy;
	if (minimum > radius || maximum < -radius) return 0;

	fe = SlSimdMath::Abs(SlSimdMath::SlVec(e1));
	// X01 (e1.z, e1.y)
	p0 = e1.Z() * v0.Y() - e1.Y() * v0.Z();
	p2 = e1.Z() * v2.Y() - e1.Y() * v2.Z();
	if (p0 < p2) { minimum = p0; maximum = p2; }
	else { minimum = p2; maximum = p0; }
	radius = fe.Z() * hy + fe.Y() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Y02 (e1.z, e1.x)
	p0 = -e1.Z() * v0.X() + e1.X() * v0.Z();
	p2 = -e1.Z() * v2.X() + e1.X() * v2.Z();
	if (p0 < p2) { minimum = p0; maximum = p2; }
	else { minimum = p2; maximum = p0; }
	radius = fe.Z() * hx + fe.X() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Z0 (e1.y, e1.x)
	p0 = e1.Y() * v0.X() - e1.X() * v0.Y();
	p1 = e1.Y() * v1.X() - e1.X() * v1.Y();
	if (p0 < p1) { minimum = p0; maximum = p1; }
	else { minimum = p1; maximum = p0; }
	radius = fe.Y() * hx + fe.X() * hy;
	if (minimum > radius || maximum < -radius) return 0;

	fe = SlSimdMath::Abs(SlSimdMath::SlVec(e2));
	// X2 (e2.z, e2.y)
	p0 = e2.Z() * v0.Y() - e2.Y() * v0.Z();
	p1 = e2.Z() * v1.Y() - e2.Y() * v1.Z();
	if (p0 < p1) { minimum = p0; maximum = p1; }
	else { minimum = p1; maximum = p0; }
	radius = fe.Z() * hy + fe.Y() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Y1 (e2.z, e2.x)
	p0 = -e2.Z() * v0.X() + e2.X() * v0.Z();
	p1 = -e2.Z() * v1.X() + e2.X() * v1.Z();
	if (p0 < p1) { minimum = p0; maximum = p1; }
	else { minimum = p1; maximum = p0; }
	radius = fe.Z() * hx + fe.X() * hz;
	if (minimum > radius || maximum < -radius) return 0;
	// Z12 (e2.y, e2.x)
	p1 = e2.Y() * v1.X() - e2.X() * v1.Y();
	p2 = e2.Y() * v2.X() - e2.X() * v2.Y();
	if (p2 < p1) { minimum = p2; maximum = p1; }
	else { minimum = p1; maximum = p2; }
	radius = fe.Y() * hx + fe.X() * hy;
	if (minimum > radius || maximum < -radius) return 0;
	return 1;
}

void SlCollisionAlgorithmTriangleBox::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	SlCollShape* triangle;
	SlCollShape* box;
	if (data.m_info.m_pShapeA->m_shapeType == SlCollShape::kShape_Triangle)
	{
		triangle = data.m_info.m_pShapeA;
		box = data.m_info.m_pShapeB;
	}
	else
	{
		triangle = data.m_info.m_pShapeB;
		box = data.m_info.m_pShapeA;
	}
	SlSimdMath::SlMatrix4A toBox;
	const SlSimdMath::SlMatrix4& inverse = box->GetInverseWorldTransform();
	SlSimdMath::MultiplyN(triangle->m_worldTransform, SlSimdMath::SlMatN(SlSimdMath::SlVec(inverse.row[0]),
		SlSimdMath::SlVec(inverse.row[1]), SlSimdMath::SlVec(inverse.row[2]),
		SlSimdMath::SlVec(inverse.row[3]))).Store(toBox.Floats());
	if (TriBoxOverlap(static_cast<SlCollShapeBox*>(box), static_cast<SlCollShapeTriangle*>(triangle), toBox.AsMatrix4()) == 0)
	{
		return;
	}
	if (data.m_update != 0)
	{
		data.m_pTable->m_algorithms[SlCollisionAlgorithmTable::kAlgorithm_ConvexConvex]->ProcessCollision(data);
		return;
	}
	SlCollisionResultInfo info;
	info.m_pObjectA = data.m_info.m_pObjectA;
	info.m_pObjectB = data.m_info.m_pObjectB;
	info.m_pShapeA = data.m_info.m_pShapeA;
	info.m_pShapeB = data.m_info.m_pShapeB;
	data.m_pResultInterface->AddOverlap(info);
}
