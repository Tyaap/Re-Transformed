// SlCollShapeSphere.cpp: split from SlCollShape.cpp (the Wii U object SlCollShapeSphere holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// Spheres (radius 1 by default)

SlCollShapeSphere::SlCollShapeSphere()
{
	m_radius = 1.0f;
	m_shapeType = kShape_Sphere;
}

void SlCollShapeSphere::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	const SlVec half(m_radius, m_radius, m_radius, 0.0f);
	const SlVec x = SplatX(half) * Abs(SlVec(transform.row[0]));
	const SlVec y = SplatY(half) * Abs(SlVec(transform.row[1]));
	const SlVec z = SplatZ(half) * Abs(SlVec(transform.row[2]));
	m_aabb.Set(SlVec(transform.row[3]), x + y + z);
}

// a solid sphere: 2/5 m r^2 about every axis
void SlCollShapeSphere::GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const
{
	const float moment = static_cast<float>(mass * 0.4f * m_radius * m_radius);
	inertia = SlSimdMath::SlVec::Splat(moment);
}

// the direction scaled to the radius (the SSE reciprocal square root with one Newton step); +x
// for no direction
void SlCollShapeSphere::GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const
{
	using namespace SlSimdMath;
	const SlVec d(direction);
	const float lengthSq = LengthSq3(d).X();
	if (lengthSq > 0.0f)
	{
		vertex = d;
		vertex = Normalise3(d);
		vertex = SlVec::Splat(m_radius) * SlVec(vertex);
		return;
	}
	vertex = SlSimdMath::SlVec(m_radius, 0.0f, 0.0f, 0.0f);
}
