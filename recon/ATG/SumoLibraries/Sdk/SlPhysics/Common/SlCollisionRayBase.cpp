// A ray base is a phantom with a filter and an object to ignore; testing its pairs hands each object
// that may be hit (a collision object, not a phantom, active, of a collision type the ray tests) to
// the ray's object callback. A concave shape's triangles are tested one at a time in the shape's
// local space (Moller-Trumbore, 1e-6 for a parallel ray); a hit (in front, or anywhere when double
// sided) goes to the listener, which gives the result to fill in.
//
// SlRayIntersectTriangle's name is descriptive.
#include "SlPhysics/Common/SlCollisionRayBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include <intrin.h>
#include <malloc.h>
#include <math.h>
#include <string.h>

// The ray base

SlCollisionRayBase::SlCollisionRayBase()
{
	m_pFilter = 0;
	m_pIgnoreObject = 0;
	m_useCachedHits = 0;
	SetName("SlCollisionRayBase");
	m_typeFlags |= kType_Ray;
}

int SlCollisionRayBase::PassesFilter(SlCollisionObject* object) const
{
	if (object == m_pIgnoreObject)
	{
		return 0;
	}
	if (m_pFilter != 0)
	{
		return m_pFilter->AcceptObject(object);
	}
	return 1;
}

// the pairs the sweep and prune found for the ray (copied out under its lock), each object that may
// be hit handed to the object callback with its sweep and prune id
void SlCollisionRayBase::RayTestAllPairs(unsigned int collisionType)
{
	if (m_pWorld == 0)
	{
		return;
	}
	SetActive(true);
	m_pWorld->m_pSAP->Lock();
	const unsigned int count = m_pairs.m_numPairs;
	SlCollisionPair* const pairs = static_cast<SlCollisionPair*>(_alloca(count * sizeof(SlCollisionPair)));
	if (count)
	{
		__movsd(reinterpret_cast<unsigned long*>(pairs), reinterpret_cast<const unsigned long*>(m_pairs.m_pPairs), count * sizeof(SlCollisionPair) / 4);
	}
	m_pWorld->m_pSAP->Unlock();

	for (unsigned int i = 0; i < count; ++i)
	{
		const SlCollisionPair& pair = pairs[i];
		SlCollisionObject* other;
		unsigned short otherId;
		if (pair.m_pObjectA == this)
		{
			otherId = pair.m_idB;
			other = static_cast<SlCollisionObject*>(pair.m_pObjectB);
		}
		else
		{
			otherId = pair.m_idA;
			other = static_cast<SlCollisionObject*>(pair.m_pObjectA);
		}
		if ((other->m_typeFlags & kType_Phantom) != 0 || (other->m_typeFlags & kType_CollisionObject) == 0 || (other->m_stateFlags & kState_Active) == 0)
		{
			continue;
		}
		if (other == m_pIgnoreObject || (m_pFilter != 0 && m_pFilter->AcceptObject(other) == 0))
		{
			continue;
		}
		SlCollShape* const shape = other->m_pShape;
		if (shape != 0 && (shape->m_collisionType & collisionType) != 0)
		{
			RayTestAllPairsObjectCallback(other, shape, otherId);
		}
	}
}

// The ray-cast triangle: the ray taken into the shape's local space (or the object's, for a shape
// that is not given; or left alone without an object)

void SlRayCastTriangle::SetupForProcess(SlCollisionObject* object, const SlCollShape* shape, const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, unsigned int doubleSided, unsigned short sapHandle, SlRayCastTriangleListener* listener, unsigned int collisionMask)
{
	using namespace SlSimdMath;
	m_pObject = object;
	m_sapHandle = sapHandle;
	if (object == 0)
	{
		m_localStart = start;
		m_localDirection = direction;
	}
	else if (shape != 0)
	{
		SlCollShape* const local = const_cast<SlCollShape*>(shape);
		TransformPoint(SlVec(start), local->GetInverseWorldTransform()).Store(m_localStart);
		TransformNormal(SlVec(direction), local->GetInverseWorldTransform()).Store(m_localDirection);
	}
	else
	{
		SlSimdMath::SlMatrix4 inverse;
		InverseAffine(inverse, SlMat(object->m_worldTransform));
		TransformPoint(SlVec(start), inverse).Store(m_localStart);
		TransformNormal(SlVec(direction), inverse).Store(m_localDirection);
	}
	m_collisionMask = collisionMask;
	m_doubleSided = doubleSided;
	m_pListener = listener;
}

// the ray (origin, direction) against the triangle (v0 and the edges e1 = v1 - v0, e2 = v2 - v0): the
// fraction along the ray comes back when it crosses the triangle within the segment
int SlRayIntersectTriangle(float& fraction, const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& edge1, const SlSimdMath::SlVector4& vertex0, const SlSimdMath::SlVector4& edge2, const SlSimdMath::SlVector4& direction)
{
	typedef SlSimdMath::SlVec V;
	const V zero = _mm_set_ss(0.0f);
	const V one = _mm_set_ss(1.0f);
	const V e1(edge1);
	const V dir(direction);
	const V p = SlSimdMath::Cross3(dir, V(edge2));
	const V determinant = SlSimdMath::Dot3(e1, p);
	if (determinant.X() > V(_mm_set_ss(-1e-6f)).X() && determinant.X() < V(_mm_set_ss(1e-6f)).X())
	{
		return 0;
	}
	const V inverse = one / determinant;
	const V t = V(origin) - V(vertex0);
	const V u = SlSimdMath::Dot3(t, p) * inverse;
	if (u.X() < zero.X() || u.X() > one.X())
	{
		return 0;
	}
	const V q = SlSimdMath::Cross3(t, e1);
	const V v = SlSimdMath::Dot3(dir, q) * inverse;
	if (v.X() < zero.X() || (v + u).X() > one.X())
	{
		return 0;
	}
	const float along = (SlSimdMath::Dot3(V(edge2), q) * inverse).X();
	if (along < zero.X() || along > one.X())
	{
		return 0;
	}
	fraction = along;
	return 1;
}
