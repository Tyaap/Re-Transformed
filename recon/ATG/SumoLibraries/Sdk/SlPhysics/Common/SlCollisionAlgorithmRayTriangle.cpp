// SlCollisionAlgorithmRayTriangle.cpp: split from SlCollisionRayBase.cpp (the Wii U object SlCollisionAlgorithmRayTriangle holds these functions).
#include "SlPhysics/Common/SlCollisionRayBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include <intrin.h>
#include <malloc.h>
#include <math.h>
#include <string.h>

// a triangle of a matching material crossed by the ray (and facing it, unless double sided) is a
// hit: the listener gives the result, which takes the point and normal back in world space
void SlRayCastTriangle::ProcessTriangle(const SlCollTriangleData& triangle)
{
	using namespace SlSimdMath;
	if ((triangle.m_material[0] & m_collisionMask) == 0 && m_collisionMask != 0xFFFFFFFF)
	{
		return;
	}
	const SlVector4* const v = triangle.m_pVertices;
	SlVector4 edge1;
	SlVector4 edge2;
	(SlVec(v[1]) - SlVec(v[0])).Store(edge1);
	(SlVec(v[2]) - SlVec(v[0])).Store(edge2);
	float fraction = 1.0e6f;
	if (!SlRayIntersectTriangle(fraction, m_localStart, edge1, v[0], edge2, m_localDirection))
	{
		return;
	}
	SlVec normal = Cross3(SlVec(edge1), SlVec(edge2));
	if (m_doubleSided == 0 && !(Dot3(SlVec(m_localDirection), normal).X() <= SlVec::Scalar(0.0f).X()))   // a facing-away (or NaN) hit dropped
	{
		return;
	}
	if (m_pListener == 0)
	{
		return;
	}
	const float along = fraction;
	SlCollisionRayCastResult* const result = m_pListener->GetRayResultFillIn(fraction);
	if (result == 0)
	{
		return;
	}
	normal = Normalise3(normal);
	SlVec point = SlVec::Splat(along) * SlVec(m_localDirection) + SlVec(m_localStart);
	if (m_pObject != 0)
	{
		normal = TransformNormal(normal, m_pObject->m_worldTransform);
		point = TransformPoint(point, m_pObject->m_worldTransform);
	}
	normal.Store(result->m_normal);
	point.Store(result->m_point);
	Normalise3(SlVec(result->m_normal)).Store(result->m_normal);
	const float distance = fraction;
	result->m_distance = distance;
	for (int i = 0; i < 4; ++i)
	{
		result->m_material[i] = triangle.m_material[i];
	}
	result->m_pObject = m_pObject;
	result->m_sapHandle = m_sapHandle;
	if (v != 0)
	{
		result->m_triangle0 = v[0];
		result->m_triangle1 = v[1];
		result->m_triangle2 = v[2];
		result->m_onTriangle = 1;
	}
	else
	{
		result->m_onTriangle = 0;
	}
	result->m_hit = distance != 1.0e6;
}
