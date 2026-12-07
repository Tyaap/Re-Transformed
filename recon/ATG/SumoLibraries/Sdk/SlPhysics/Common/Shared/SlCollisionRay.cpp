// A ray cast writes its hits, sorted by distance, to the caller's result array (or to the ray's own
// single result when none is given). Casting first tests the last cast's best hit again when asked
// (its triangle alone); when that refills every result nothing more is done. Otherwise the ray's
// bounds go to the sweep and prune and its pairs are tested: the whole segment at once, or in steps
// of the given length (each step's distances rescaled to fractions of the whole ray) until the
// results are full. Convex shapes are tested by GJK, concave ones triangle by triangle, groups child
// by child.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <malloc.h>
#include <math.h>
#include <new>
#include <float.h>
#include "SlPhysics/Common/SlCollisionSimplex.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

SlCollisionRay::SlCollisionRay()
{
	SetResultPointers(0, 1);
	m_numHits = 0;
	m_doubleSided = 0;
	m_collisionMask = 0;
	m_stepStart = 0.0f;
	m_stepLength = 0.0f;
	m_rayLength = 0.0f;
	m_stepping = 0;
}

// the members and bases go by themselves
SlCollisionRay::~SlCollisionRay()
{
}

// no hits: every result empty again
void SlCollisionRay::ClearCachedTris()
{
	m_numHits = 0;
	for (unsigned int i = 0; i < m_numResults; ++i)
	{
		m_pResults[i].m_distance = 1.0e6f;
		m_pResults[i].m_hit = 0;
	}
}

int SlCollisionRay::RayCast(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, unsigned int collisionType, SlCollisionObject* ignore, unsigned int doubleSided, float stepLength, unsigned int collisionMask)
{
	if (m_pWorld == 0)
	{
		ClearCachedTris();
		return 0;
	}
	m_doubleSided = doubleSided;
	m_collisionMask = collisionMask;
	m_start = SlSimdMath::SlVec(start);
	m_direction = SlSimdMath::SlVec(direction);
	m_pIgnoreObject = ignore;

	int castAgain = 1;
	if (m_useCachedHits != 0)
	{
		// the best hit of the last cast tested again on its own triangle
		const unsigned int count = m_numHits != 0;
		if (count != 0)
		{
			SlRayCastTriangle* const triangles = static_cast<SlRayCastTriangle*>(_alloca(count * sizeof(SlRayCastTriangle)));
			SlCollTriangleData* const data = static_cast<SlCollTriangleData*>(_alloca(count * sizeof(SlCollTriangleData)));
			int* const ready = static_cast<int*>(_alloca(count * sizeof(int)));
			for (unsigned int i = 0; i < count; ++i)
			{
				ready[i] = 0;
				if (m_pResults[i].m_onTriangle == 0)
				{
					continue;
				}
				SlCollisionObject* const object = m_pResults[i].m_pObject;
				if (object == 0 || (object->m_stateFlags & kState_Active) == 0 || PassesFilter(object) == 0)
				{
					continue;
				}
				SlCollShape* const shape = object->m_pShape;
				if (shape == 0 || (shape->m_collisionType & collisionType) == 0)
				{
					continue;
				}
				new (&triangles[i]) SlRayCastTriangle();
				triangles[i].SetupForProcess(object, shape, m_start, m_direction, m_doubleSided, m_pResults[i].m_sapHandle, this, m_collisionMask);
				data[i].m_pVertices = &m_pResults[i].m_triangle0;
				const unsigned int* const material = m_pResults[i].m_material;
				data[i].m_material[0] = material[0];
				data[i].m_material[1] = material[1];
				data[i].m_material[2] = material[2];
				data[i].m_material[3] = material[3];
				ready[i] = 1;
			}
			ClearCachedTris();
			for (unsigned int i = 0; i < count; ++i)
			{
				if (ready[i] != 0)
				{
					triangles[i].ProcessTriangle(data[i]);
				}
			}
			if (m_numHits == count)
			{
				castAgain = 0;
			}
		}
	}
	if (m_pWorld != 0)
	{
		if (castAgain != 0)
		{
			ClearCachedTris();

			using namespace SlSimdMath;
			const SlVec step = _mm_load_ss(&stepLength);
			const SlVec zero = _mm_set_ss(0.0f);
			if (!(step.X() > zero.X()))
			{
				// the whole segment at once
				const SlVec half = SlVec::Splat(0.5f) * SlVec(m_direction);
				if (m_pShape == 0)
				{
					m_aabb.Set(half + SlVec(m_start), half);
					if (m_pWorld != 0 && m_sapHandle != SlCollShape::kNoSAPHandle)
					{
						m_pWorld->m_pSAP->UpdateObject(&m_aabb, m_sapHandle);
					}
				}
				RayTestAllPairs(collisionType);
			}
			else
			{
				// in steps of the length along the ray, until the results are full
				const SlVec lengthSquared = LengthSq3(SlVec(m_direction));
				const SlVec inverseLength = SplatX(InvLength(lengthSquared));
				const SlVector4 unit = inverseLength * SlVec(m_direction);
				const SlVector4 length = lengthSquared * inverseLength;
				SlVector4 remaining = length;
				const SlVector4 savedStart = m_start;
				SlVector4 position = m_start;
				const SlVector4 savedDirection = m_direction;
				SlVector4 travelled = zero;
				while (SlVec(remaining).X() > zero.X())
				{
					const SlVector4 thisStep = Min(step, SlVec(remaining));
					remaining = SlVec(remaining) - SlVec(thisStep);
					const SlVec direction = SplatX(SlVec(thisStep)) * SlVec(unit);
					m_direction = direction;
					m_start = SlVec(position);
					const SlVec half = SlVec::Splat(0.5f) * direction;
					if (m_pShape == 0)
					{
						m_aabb.Set(half + SlVec(position), half);
						if (m_pWorld != 0 && m_sapHandle != SlCollShape::kNoSAPHandle)
						{
							m_pWorld->m_pSAP->UpdateObject(&m_aabb, m_sapHandle);
						}
					}
					m_stepStart = SlVec(travelled).X();
					m_stepLength = SlVec(thisStep).X();
					m_rayLength = SlVec(length).X();
					m_stepping = 1;
					RayTestAllPairs(collisionType);
					position = SlVec(position) + SlVec(m_direction);
					travelled = SlVec(thisStep) + SlVec(travelled);
					m_stepping = 0;
					if (m_numHits == m_numResults)
					{
						remaining = zero;
					}
				}
				m_start = SlVec(savedStart);
				m_direction = SlVec(savedDirection);
			}
		}
	}
	else
	{
		ClearCachedTris();
	}
	return m_numHits != 0;
}

// an object's shape against the ray: convex shapes (kinds below 4) by GJK, concave ones (4 and 5)
// triangle by triangle within the ray's bounds, a group (6) child by child
void SlCollisionRay::RayTestAllPairsObjectCallback(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle)
{
	const int kind = shape->m_shapeType;
	if (kind < 4)
	{
		SlCollisionConvexRayCast::PerformRayCast(static_cast<SlCollShapeConvex*>(shape), m_start, m_direction, object, sapHandle, this);
		return;
	}
	if (static_cast<unsigned int>(kind - 4) <= 1)
	{
		SlRayCastTriangle triangle;
		triangle.SetupForProcess(object, shape, m_start, m_direction, m_doubleSided, sapHandle, this, m_collisionMask);
		static_cast<SlCollShapeConcave*>(shape)->ProcessTriangles(m_aabb, triangle, sapHandle);
		return;
	}
	if (kind == SlCollShape::kShape_Group)
	{
		SlCollShapeGroup* const group = static_cast<SlCollShapeGroup*>(shape);
		for (unsigned int i = 0; i < group->m_children.m_count; ++i)
		{
			RayTestAllPairsObjectCallback(object, group->m_children[i].m_pShape, sapHandle);
		}
	}
}

// the result a hit at the distance goes in (none when the results are full and it is the furthest):
// the results stay sorted by distance; a stepped cast's distance becomes a fraction of the whole ray
SlCollisionRayCastResult* SlCollisionRay::GetRayResultFillIn(float& distance)
{
	if (m_stepping != 0)
	{
		// the stepped distance held as a float before the divide (0x004319CE)
		const float stepped = distance * m_stepLength + m_stepStart;
		distance = stepped / m_rayLength;
	}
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
			++m_numHits;
			return &m_pResults[m_numHits - 1];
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
	if (hits + 1 <= m_numResults)
	{
		m_numHits = hits + 1;
	}
	return &m_pResults[at];
}

void SlCollisionRay::SetResultPointers(SlCollisionRayCastResult* results, unsigned int count)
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

// A convex shape's furthest point along a world direction, in world space.
void SlCollisionConvexRayCast::GetWorldSupport(const SlCollShapeConvex* shape, const SlSimdMath::SlVector4& direction,
	const SlSimdMath::SlMatrix4& transform, SlSimdMath::SlVector4& out)
{
	using namespace SlSimdMath;
	SlVector4 local;
	InverseRotate(SlVec(direction), SlMat(transform)).Store(local);
	shape->GetLocalSupporVert(local, out);
	TransformPoint(SlVec(out), transform).Store(out);
}

// PerformRayCast: a ray against a convex shape by Bullet's subsimplex convex cast. The work is
// done relative to the shape's origin (its rotation alone transforms the support points): the
// ray's point x starts at the ray's start and r is the ray's direction. Each step takes the
// shape's support point against the closest-point direction v; when v points along the
// support (v . w > 0) the ray moves forward to that plane (it misses when v does not point back
// along the ray) and the simplex starts again; the point joins the simplex and v becomes the
// simplex's closest point. Up to 32 steps until v vanishes. A hit at fraction lambda goes to the
// listener: the point on the ray, the normal (v at the last advance; the ray's reverse
// direction when the start was inside), the object and its handle.
void SlCollisionConvexRayCast::PerformRayCast(SlCollShapeConvex* shape, const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction,
	const SlCollisionObject* object, unsigned short sapHandle, SlRayCastTriangleListener* listener)
{
	using namespace SlSimdMath;
	const int kMaxIterations = 32;

	// the shape moved back by the ray's start and by its end (the ray stays at the origin)
	const SlVec startPoint = SetW(SlVec(start), SlVec(cWAxis));
	const SlMat fromOffset(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SetW(startPoint * SlVec(g_SlVector4_NegativeOne), SlVec(cOne)));
	const SlMat toOffset(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SetW((SlVec(direction) + startPoint) * SlVec(g_SlVector4_NegativeOne), SlVec(cOne)));
	const SlMat from = Multiply(shape->m_worldTransform, fromOffset);
	const SlMat to = Multiply(shape->m_worldTransform, toOffset);
	SlMatrix4 rotation;
	SlMat(from.r[0], from.r[1], from.r[2], SlVec(cWAxis)).Store(rotation);
	const SlVec rayStart = from.r[3] * SlVec(g_SlVector4_NegativeOne);
	SlVector4 r;
	((to.r[3] - from.r[3]) * SlVec(g_SlVector4_NegativeOne)).Store(r);

	SlVector4 x;
	rayStart.Store(x);
	SlVector4 support;
	GetWorldSupport(shape, r, rotation, support);
	SlVector4 v;
	(SlVec(x) - SlVec(support)).Store(v);
	SlVec lambda = _mm_set_ss(0.0f);
	SlSimplex simplex;
	simplex.m_cachedV = g_SlVector4_Zero;
	simplex.m_numVertices = 0;
	float dist2 = Dot3(SlVec(v), SlVec(v)).X();
	int maxIterations = kMaxIterations;
	SlVector4 normal;
	normal = g_SlVector4_Zero;
	while (dist2 > FLT_EPSILON && maxIterations-- != 0)
	{
		GetWorldSupport(shape, v, rotation, support);
		SlVec w = SlVec(x) - SlVec(support);
		const SlVec vDotW = Dot3(SlVec(v), w);
		if (vDotW.X() > 0.0f)
		{
			const SlVec vDotR = Dot3(SlVec(v), SlVec(r));
			if (vDotR.X() >= -(FLT_EPSILON * FLT_EPSILON))
			{
				return;
			}
			lambda = lambda - vDotW / vDotR;
			(SplatX(lambda) * SlVec(r) + rayStart).Store(x);
			simplex.m_cachedV = g_SlVector4_Zero;
			simplex.m_numVertices = 0;
			w = SlVec(x) - SlVec(support);
			normal = v;
		}
		w.Store(simplex.m_simplexVectorW[simplex.m_numVertices]);
		simplex.m_simplexPointsP[simplex.m_numVertices] = x;
		simplex.m_simplexPointsQ[simplex.m_numVertices] = support;
		++simplex.m_numVertices;
		const bool closest = simplex.UpdateClosest();
		v = simplex.m_cachedV;
		if (!closest)
		{
			dist2 = 0.0f;
		}
		else
		{
			dist2 = Dot3(SlVec(v), SlVec(v)).X();
			if (dist2 > 0.0f)
			{
				normal = v;
			}
		}
	}

	float distance = lambda.X();
	SlCollisionRayCastResult* const result = listener->GetRayResultFillIn(distance);
	if (result == 0)
	{
		return;
	}
	SlVec hitNormal = SlVec(normal);
	if (lambda.X() == 0.0f)
	{
		hitNormal = Normalise3(SlVec(direction)) * SlVec(g_SlVector4_NegativeOne);
	}
	Normalise3(hitNormal).Store(result->m_normal);
	(SplatX(lambda) * SlVec(direction) + SlVec(start)).Store(result->m_point);
	Normalise3(SlVec(result->m_normal)).Store(result->m_normal);
	result->m_distance = distance;
	unsigned int material[4];   // only the first and last words are set
	material[0] = 0;
	material[3] = 0;
	for (int i = 0; i < 4; ++i)
	{
		result->m_material[i] = material[i];
	}
	result->m_pObject = const_cast<SlCollisionObject*>(object);
	result->m_sapHandle = sapHandle;
	result->m_onTriangle = 0;
	result->m_hit = distance != 1.0e6;
}
