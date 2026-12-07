// A sphere against a triangle (either way round), in the sphere's space: the triangle's point
// nearest the sphere's centre (Ericson's Voronoi-region walk) inside the radius is a touch. An
// update reports the penetration along the line from that point to the centre (the triangle's
// face normal when the centre lies on the triangle), with the sphere's deepest point along it.
// The edge-BC region's point is measured from vertex A in the executable (Ericson has B); kept.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void SlCollisionAlgorithmSphereTriangle::ClosestPointOnTriangleToPoint(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4* vertices, SlSimdMath::SlVector4& closest)
{
	using SlSimdMath::SlVec;
	const SlVec a(vertices[0]);
	const SlVec b(vertices[1]);
	const SlVec c(vertices[2]);
	const SlVec p(point);
	const SlVec ab = b - a;
	const SlVec ac = c - a;

	// the vertex A region
	const SlVec ap = p - a;
	const float d1 = SlSimdMath::Dot3(ap, ab).X();
	const float d2 = SlSimdMath::Dot3(ap, ac).X();
	if (d1 <= 0.0f && d2 <= 0.0f)
	{
		a.Store(closest);
		return;
	}

	// the vertex B region
	const SlVec bp = p - b;
	const float d3 = SlSimdMath::Dot3(bp, ab).X();
	const float d4 = SlSimdMath::Dot3(bp, ac).X();
	if (d3 >= 0.0f && d4 <= 0.0f)
	{
		b.Store(closest);
		return;
	}

	// the edge AB region
	const float vc = d1 * d4 - d3 * d2;
	const float abDenominator = d1 - d3;
	if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f && abDenominator != 0.0f)
	{
		(d1 / abDenominator * ab + a).Store(closest);
		return;
	}

	// the vertex C region
	const SlVec cp = p - c;
	const float d5 = SlSimdMath::Dot3(cp, ab).X();
	const float d6 = SlSimdMath::Dot3(cp, ac).X();
	if (d6 >= 0.0f && d5 <= 0.0f)
	{
		c.Store(closest);
		return;
	}

	// the edge AC region
	const float vb = d5 * d2 - d1 * d6;
	const float acDenominator = d2 - d6;
	if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f && acDenominator != 0.0f)
	{
		(d2 / acDenominator * ac + a).Store(closest);
		return;
	}

	// the edge BC region
	const float va = d3 * d6 - d5 * d4;
	const float toC = d4 - d3;
	const float fromC = d5 - d6;
	const float bcDenominator = toC + fromC;
	if (va <= 0.0f && toC >= 0.0f && fromC >= 0.0f && bcDenominator != 0.0f)
	{
		(toC / bcDenominator * (c - b) + a).Store(closest);
		return;
	}

	// inside the face
	const float sum = va + vb + vc;
	const float denominator = sum != 0.0f ? 1.0f / sum : 0.0f;
	const float v = vb * denominator;
	const float w = vc * denominator;
	(v * ab + a + w * ac).Store(closest);
}

void SlCollisionAlgorithmSphereTriangle::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	using SlSimdMath::SlVec;
	SlCollShapeSphere* sphere = 0;
	SlCollShapeTriangle* triangle = 0;
	if (data.m_info.m_pShapeA->m_shapeType == SlCollShape::kShape_Sphere)
	{
		sphere = static_cast<SlCollShapeSphere*>(data.m_info.m_pShapeA);
		triangle = static_cast<SlCollShapeTriangle*>(data.m_info.m_pShapeB);
	}
	else if (data.m_info.m_pShapeB->m_shapeType == SlCollShape::kShape_Sphere)
	{
		sphere = static_cast<SlCollShapeSphere*>(data.m_info.m_pShapeB);
		triangle = static_cast<SlCollShapeTriangle*>(data.m_info.m_pShapeA);
	}

	// the triangle in the sphere's space
	SlSimdMath::SlVector4 world[3];
	SlSimdMath::SlVector4 local[3];
	world[0] = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[0]), triangle->m_worldTransform);
	world[1] = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[1]), triangle->m_worldTransform);
	world[2] = SlSimdMath::TransformPoint(SlVec(triangle->m_pVertices[2]), triangle->m_worldTransform);
	local[0] = SlSimdMath::TransformPoint(SlVec(world[0].m), sphere->GetInverseWorldTransform());
	local[1] = SlSimdMath::TransformPoint(SlVec(world[1].m), sphere->GetInverseWorldTransform());
	local[2] = SlSimdMath::TransformPoint(SlVec(world[2].m), sphere->GetInverseWorldTransform());

	SlSimdMath::SlVector4 nearest;
	// the sphere's centre is its space's origin
	ClosestPointOnTriangleToPoint(g_SlVector4_Zero, &local[0], nearest);
	const SlVec toNearest(nearest.m);
	const float distanceSq = SlSimdMath::Dot3(toNearest, toNearest).X();
	const float radius = sphere->m_radius;
	if (!(distanceSq <= radius * radius))
	{
		return;
	}
	SlCollisionResultInfo info;
	if (data.m_update == 0)
	{
		info.m_pObjectA = data.m_info.m_pObjectA;
		info.m_pObjectB = data.m_info.m_pObjectB;
		info.m_pShapeA = data.m_info.m_pShapeA;
		info.m_pShapeB = data.m_info.m_pShapeB;
		data.m_pResultInterface->AddOverlap(info);
		return;
	}

	SlSimdMath::SlVector4 normal;
	if (distanceSq > 1e-4f)   // (a float epsilon compared as a double)
	{
		normal = SlSimdMath::Normalise3(toNearest);
	}
	else
	{
		normal = SlSimdMath::Normalise3(SlSimdMath::Cross3(SlVec(local[2].m) - SlVec(local[0].m), SlVec(local[1].m) - SlVec(local[0].m)));
	}
	const SlVec spherePoint = SlSimdMath::TransformPoint(sphere->m_radius * SlVec(normal.m), sphere->m_worldTransform);
	const SlVec trianglePoint = SlSimdMath::TransformPoint(toNearest, sphere->m_worldTransform);
	SlSimdMath::SlVector4 pointA;
	SlSimdMath::SlVector4 pointB;
	if (data.m_info.m_pShapeA->m_shapeType == SlCollShape::kShape_Sphere)
	{
		normal = SlVec(normal.m) * SlSimdMath::SlVec(g_SlVector4_NegativeOne);
		pointA = spherePoint;
		pointB = trianglePoint;
	}
	else
	{
		pointB = spherePoint;
		pointA = trianglePoint;
	}
	normal = SlSimdMath::Normalise3(SlSimdMath::TransformNormal(SlVec(normal.m), sphere->m_worldTransform));
	info.m_pObjectA = data.m_info.m_pObjectA;
	info.m_pObjectB = data.m_info.m_pObjectB;
	info.m_pShapeA = data.m_info.m_pShapeA;
	info.m_pShapeB = data.m_info.m_pShapeB;
	data.m_pResultInterface->AddPenetration(info, normal, pointA, pointB);
}
