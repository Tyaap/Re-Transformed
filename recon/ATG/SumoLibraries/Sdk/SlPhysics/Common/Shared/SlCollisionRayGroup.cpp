// A ray group casts several rays at once (a car's wheels): each ray that still needs casting gets a
// box around its segment, the group's bounds around all of them go to the sweep and prune, and each
// object of the group's pairs is tested against every such ray. A ray's hits go, sorted by distance,
// to its own results. With cached hits the last cast's hits are tested again first, triangle by
// triangle; a ray that finds them all again is not cast this time.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <malloc.h>
#include <math.h>
#include <new>
#include <string.h>
#include "SlPhysics/Common/SlCollisionRayBase.h"

namespace
{
	typedef SlSimdMath::SlVector4 Vec;
	using SlSimdMath::SlVec;
}

// A ray of the group

InternalRay::InternalRay()
{
	m_collisionMask = 0xFFFFFFFF;
	m_numHits = 0;
	SetResultPointers(0, 1);
}

// the result a hit at the distance goes in (none when the results are full and it is the furthest):
// the results stay sorted by distance
SlCollisionRayCastResult* InternalRay::GetRayResultFillIn(float& distance)
{
	const unsigned int hits = m_numHits;
	unsigned int at = 0;
	for (; at < hits; ++at)
	{
		if (distance < m_pResults[at].m_distance)
		{
			break;
		}
	}
	if (at == hits)
	{
		if (hits < m_numResults)
		{
			m_numHits = hits + 1;
			return &m_pResults[hits];
		}
		return 0;
	}
	// the results moved down one place to make room (the PC moves all of them, from the last kept)
	unsigned int last = hits;
	if (last >= m_numResults - 1)
	{
		last = m_numResults - 1;
	}
	for (unsigned int k = last; k != 0; --k)
	{
		m_pResults[k] = m_pResults[k - 1];
	}
	if (m_numHits + 1 <= m_numResults)
	{
		++m_numHits;
	}
	return &m_pResults[at];
}

void InternalRay::SetResultPointers(SlCollisionRayCastResult* results, unsigned int count)
{
	if (results == 0)
	{
		results = &m_ownResult;
	}
	m_pResults = results;
	if (count == 0)
	{
		count = 1;
	}
	m_numResults = count;
}

// no hits (every result empty again), and the ray needs casting
void InternalRay::ClearResults()
{
	m_numHits = 0;
	m_needsCast = 1;
	for (unsigned int i = 0; i < m_numResults; ++i)
	{
		m_pResults[i].m_distance = 1.0e6f;
		m_pResults[i].m_hit = 0;
	}
}

// the object to test (none: the rays stay in world space), and every ray that needs casting taken
// into its space; the callback's mask gathers the rays' materials
void SlRayCastGroupTriangleCallBack::SetupForProcess(SlCollisionObject* object, unsigned int doubleSided, unsigned short sapHandle)
{
	m_doubleSided = doubleSided;
	m_sapHandle = sapHandle;
	m_pObject = object;
	m_collisionMask = 0;
	SlCoreArray<InternalRay>& rays = *m_pRays;
	if (object == 0)
	{
		for (unsigned int i = 0; i < rays.m_count; ++i)
		{
			InternalRay& ray = rays[i];
			if (ray.m_needsCast != 0)
			{
				ray.m_localStart = ray.m_start;
				ray.m_localDirection = ray.m_direction;
				ray.m_localBounds = ray.m_bounds;
				m_collisionMask |= ray.m_collisionMask;
			}
		}
		return;
	}
	SlSimdMath::SlMatrix4 inverse;
	// the inverse of the affine transform: the 3x3 part's cofactors (crosses of the rows) over its determinant, transposed;
	// the rows' w lanes cleared, and the translation the old one taken through the new rows and negated
	const SlVec r0(object->m_worldTransform.row[0]);
	const SlVec r1(object->m_worldTransform.row[1]);
	const SlVec r2(object->m_worldTransform.row[2]);
	const SlVec c12 = SlSimdMath::Cross3(r1, r2);
	const SlVec c01 = SlSimdMath::Cross3(r0, r1);
	const SlVec c20 = SlSimdMath::Cross3(r2, r0);
	const SlVec determinant = SlSimdMath::Recip(SlSimdMath::Dot3Splat(r0, c12));
	const SlSimdMath::SlMat t = SlSimdMath::Transpose(SlSimdMath::SlMat(c12, c20, c01, SlVec(object->m_worldTransform.row[3])));
	(determinant * t.r[0]).Store(inverse.row[0]);
	(determinant * t.r[1]).Store(inverse.row[1]);
	(determinant * t.r[2]).Store(inverse.row[2]);
	inverse.row[0].W() = 0.0f;
	inverse.row[1].W() = 0.0f;
	inverse.row[2].W() = 0.0f;
	const SlVec eye(object->m_worldTransform.row[3]);
	SlSimdMath::Xor((SlSimdMath::SplatX(eye) * t.r[0] + SlSimdMath::SplatY(eye) * t.r[1] + SlSimdMath::SplatZ(eye) * t.r[2]) * determinant, SlSimdMath::SignMask()).Store(inverse.row[3]);
	inverse.row[3].W() = 1.0f;
	for (unsigned int i = 0; i < rays.m_count; ++i)
	{
		InternalRay& ray = rays[i];
		if (ray.m_needsCast != 0)
		{
			SlSimdMath::TransformPoint(SlVec(ray.m_start), inverse).Store(ray.m_localStart);
			SlSimdMath::TransformNormal(SlVec(ray.m_direction), inverse).Store(ray.m_localDirection);
			ray.m_localBounds = ray.m_bounds;
			const SlVec low(ray.m_localBounds.m_min);
			const SlVec high(ray.m_localBounds.m_max);
			const SlVec centre = SlSimdMath::TransformPoint((low + high) * SlSimdMath::SlVec(SlSimdMath::cHalf), inverse);
			const SlVec half = (high - low) * SlSimdMath::SlVec(SlSimdMath::cHalf);
			const SlVec extent = SlSimdMath::SplatY(half) * SlSimdMath::Abs(SlVec(inverse.row[1])) + SlSimdMath::SplatX(half) * SlSimdMath::Abs(SlVec(inverse.row[0])) + SlSimdMath::SplatZ(half) * SlSimdMath::Abs(SlVec(inverse.row[2]));
			(centre - extent).Store(ray.m_localBounds.m_min);
			(extent + centre).Store(ray.m_localBounds.m_max);
			m_collisionMask |= ray.m_collisionMask;
		}
	}
}

// a triangle against each ray that needs casting: one of the ray's materials, crossed by the ray (and
// facing it, unless double sided) is a hit; the ray gives the result, which takes the point and
// normal back in world space
void SlRayCastGroupTriangleCallBack::ProcessTriangle(const SlCollTriangleData& triangle)
{
	const Vec* const v = triangle.m_pVertices;
	const Vec edge1 = SlVec(v[1]) - v[0];
	const Vec edge2 = SlVec(v[2]) - v[0];
	for (unsigned int i = 0; i < m_pRays->m_count; ++i)
	{
		InternalRay& ray = (*m_pRays)[i];
		if (ray.m_needsCast == 0)
		{
			continue;
		}
		if ((triangle.m_material[0] & ray.m_collisionMask) == 0 && ray.m_collisionMask != 0xFFFFFFFF)
		{
			continue;
		}
		float fraction = 1.0e6f;
		if (!SlRayIntersectTriangle(fraction, ray.m_localStart, edge1, v[0], edge2, ray.m_localDirection))
		{
			continue;
		}
		const SlVec cross = SlSimdMath::Cross3(SlVec(edge1), SlVec(edge2));
		const float facing = SlSimdMath::Dot3(SlVec(ray.m_localDirection), cross).X();
		if (m_doubleSided == 0 && !(facing <= 0.0f))
		{
			continue;
		}
		SlCollisionRayCastResult* const result = ray.GetRayResultFillIn(fraction);
		if (result == 0)
		{
			continue;
		}
		SlVec normal = SlSimdMath::Normalise3(cross);
		SlVec point = SlVec::Splat(fraction) * SlVec(ray.m_localDirection) + SlVec(ray.m_localStart);
		if (m_pObject != 0)
		{
			normal = SlSimdMath::TransformNormal(normal, m_pObject->m_worldTransform);
			point = SlSimdMath::TransformPoint(point, m_pObject->m_worldTransform);
		}
		normal.Store(result->m_normal);
		point.Store(result->m_point);
		SlSimdMath::Normalise3(SlVec(result->m_normal)).Store(result->m_normal);
		result->m_distance = fraction;
		for (int k = 0; k < 4; ++k)
		{
			result->m_material[k] = triangle.m_material[k];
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
		result->m_hit = fraction != 1.0e6;
	}
}

// room for the rays (the caller adds them)
SlCollisionRayGroup::SlCollisionRayGroup(unsigned int count)
	: m_triangleCallBack(&m_rays)
{
	m_doubleSided = 0;
	SlSimdMath::SlVec(g_SlVector4_WAxis).Store(m_rayBounds.m_centre);
	SlSimdMath::SlVec(g_SlVector4_Zero2).Store(m_rayBounds.m_extent);
	m_rays.Reserve(count);
}

SlCollisionRayGroup::~SlCollisionRayGroup()
{
}

void SlCollisionRayGroup::ClearCachedTris()
{
	for (unsigned int i = 0; i < m_rays.m_count; ++i)
	{
		m_rays[i].ClearResults();
	}
}

void SlCollisionRayGroup::ClearCachedTri(unsigned int ray)
{
	m_rays[ray].ClearResults();
}

// Every ray cast: without a world the hits are cleared. The last cast's hits are tested again first
// (when cached hits are used; otherwise all are cleared). Each ray that still needs casting then
// gets a box around its segment, and the group's bounds around them all (also its own bounds in the
// sweep and prune when it has no shape) before its pairs are tested.
void SlCollisionRayGroup::ExecuteAllRayCasts(unsigned int collisionType, SlCollisionObject* ignore, unsigned int doubleSided)
{
	if (m_pWorld == 0)
	{
		ClearCachedTris();
		return;
	}
	const unsigned int count = m_rays.m_count;
	m_doubleSided = doubleSided;
	m_pIgnoreObject = ignore;
	if (m_useCachedHits == 0)
	{
		ClearCachedTris();
	}
	else
	{
		PerformLastTriTest(collisionType);
	}
	if (m_pWorld == 0 || count == 0)
	{
		return;
	}
	unsigned int casting = 0;
	SlVec low;
	SlVec high;
	for (unsigned int i = 0; i < count; ++i)
	{
		InternalRay& ray = m_rays[i];
		if (ray.m_needsCast == 0)
		{
			continue;
		}
		ClearCachedTri(i);
		const SlVec start(ray.m_start);
		const SlVec end = start + ray.m_direction;
		const SlVec rayLow = SlSimdMath::Min(start, end);
		const SlVec rayHigh = SlSimdMath::Max(start, end);
		rayLow.Store(ray.m_bounds.m_min);
		rayHigh.Store(ray.m_bounds.m_max);
		if (casting != 0)
		{
			low = SlSimdMath::Min(low, rayLow);
			high = SlSimdMath::Max(high, rayHigh);
		}
		else
		{
			low = rayLow;
			high = rayHigh;
		}
		++casting;
	}
	if (casting == 0)
	{
		return;
	}
	((high + low) * SlSimdMath::SlVec(SlSimdMath::cHalf)).Store(m_rayBounds.m_centre);
	// the extent is stored, then read back and halved in place.
	(high - low).Store(m_rayBounds.m_extent);
	(SlVec(m_rayBounds.m_extent) * SlSimdMath::SlVec(SlSimdMath::cHalf)).Store(m_rayBounds.m_extent);
	if (m_pShape == 0)
	{
		m_aabb.m_centre = m_rayBounds.m_centre;
		m_aabb.m_extent = m_rayBounds.m_extent;
		if (m_pWorld != 0 && m_sapHandle != SlCollShape::kNoSAPHandle)
		{
			m_pWorld->m_pSAP->UpdateObject(&m_aabb, m_sapHandle);
		}
	}
	RayTestAllPairs(collisionType);
}

void SlCollisionRayGroup::RayTestAllPairsObjectCallback(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle)
{
	RayTestObject(object, shape, sapHandle);
}

// an object's shape against the rays that need casting: convex shapes (kinds below 4) ray by ray by
// GJK, concave ones (4 and 5) triangle by triangle within the group's bounds, a group (6) child by
// child
void SlCollisionRayGroup::RayTestObject(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle)
{
	const int kind = shape->m_shapeType;
	if (kind < 4)
	{
		for (unsigned int i = 0; i < m_rays.m_count; ++i)
		{
			InternalRay& ray = m_rays[i];
			if (ray.m_needsCast != 0)
			{
				SlCollisionConvexRayCast::PerformRayCast(static_cast<SlCollShapeConvex*>(shape), ray.m_start, ray.m_direction, object, sapHandle, &ray);
			}
		}
		return;
	}
	if (static_cast<unsigned int>(kind - 4) <= 1)
	{
		m_triangleCallBack.SetupForProcess(object, m_doubleSided, sapHandle);
		static_cast<SlCollShapeConcave*>(shape)->ProcessTriangles(m_rayBounds, m_triangleCallBack, sapHandle);
		return;
	}
	if (kind == SlCollShape::kShape_Group)
	{
		SlCollShapeGroup* const group = static_cast<SlCollShapeGroup*>(shape);
		for (unsigned int i = 0; i < group->m_children.m_count; ++i)
		{
			RayTestObject(object, group->m_children[i].m_pShape, sapHandle);
		}
	}
}

// each ray's last hits tested again on their own triangles (those of objects that may still be hit,
// of a collision type the cast tests); a ray that finds as many hits again is not cast this time
void SlCollisionRayGroup::PerformLastTriTest(unsigned int collisionType)
{
	for (unsigned int r = 0; r < m_rays.m_count; ++r)
	{
		InternalRay& ray = m_rays[r];
		const unsigned int count = ray.m_numHits;
		ray.m_needsCast = 1;
		if (count == 0)
		{
			continue;
		}
		SlRayCastTriangle* const triangles = static_cast<SlRayCastTriangle*>(_alloca(count * sizeof(SlRayCastTriangle)));
		SlCollTriangleData* const data = static_cast<SlCollTriangleData*>(_alloca(count * sizeof(SlCollTriangleData)));
		int* const ready = static_cast<int*>(_alloca(count * sizeof(int)));
		for (unsigned int i = 0; i < count; ++i)
		{
			ready[i] = 0;
			const SlCollisionRayCastResult& result = ray.m_pResults[i];
			SlCollisionObject* const object = result.m_pObject;
			if (result.m_onTriangle == 0 || object == 0 || (object->m_stateFlags & kState_Active) == 0)
			{
				continue;
			}
			if (object == m_pIgnoreObject || (m_pFilter != 0 && m_pFilter->AcceptObject(object) == 0))
			{
				continue;
			}
			SlCollShape* const shape = object->m_pShape;
			if (shape == 0 || (shape->m_collisionType & collisionType) == 0)
			{
				continue;
			}
			new (&triangles[i]) SlRayCastTriangle();
			triangles[i].SetupForProcess(object, shape, ray.m_start, ray.m_direction, m_doubleSided, result.m_sapHandle, &ray, 0xFFFFFFFF);
			data[i].m_pVertices = &ray.m_pResults[i].m_triangle0;
			memcpy(data[i].m_material, ray.m_pResults[i].m_material, sizeof(data[i].m_material));
			ready[i] = 1;
		}
		ray.ClearResults();
		for (unsigned int i = 0; i < count; ++i)
		{
			if (ready[i] != 0)
			{
				triangles[i].ProcessTriangle(data[i]);
			}
		}
		if (ray.m_numHits == count)
		{
			ray.m_needsCast = 0;
		}
	}
}
