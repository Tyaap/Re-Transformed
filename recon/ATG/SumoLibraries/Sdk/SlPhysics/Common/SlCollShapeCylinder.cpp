// SlCollShapeCylinder.cpp: split from SlCollShape.cpp (the Wii U object SlCollShapeCylinder holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// Cylinders (radius and half height 0.5 along y by default)

SlCollShapeCylinder::SlCollShapeCylinder()
{
	m_radius = 0.5f;
	m_halfHeight = 0.5f;
	m_axis = 1;
	m_shapeType = kShape_Cylinder;
}

// the half height along the cylinder's axis, the radius across it
void SlCollShapeCylinder::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	SlSimdMath::SlVec half;
	switch (m_axis)
	{
	case 0:
		half = SlSimdMath::SlVec(m_halfHeight, m_radius, m_radius, 0.0f);
		break;
	case 2:
		half = SlSimdMath::SlVec(m_radius, m_radius, m_halfHeight, 0.0f);
		break;
	default:
		half = SlSimdMath::SlVec(m_radius, m_halfHeight, m_radius, 0.0f);
		break;
	}
	using namespace SlSimdMath;
	const SlVec x = SplatX(half) * Abs(SlVec(transform.row[0]));
	const SlVec y = SplatY(half) * Abs(SlVec(transform.row[1]));
	const SlVec z = SplatZ(half) * Abs(SlVec(transform.row[2]));
	m_aabb.Set(SlVec(transform.row[3]), x + y + z);
}

// a solid cylinder: m r^2 / 2 about its axis, m r^2 / 4 + m (2h)^2 / 12 across it
void SlCollShapeCylinder::GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const
{
	const float length = m_halfHeight + m_halfHeight;
	const float across = mass * 0.25f * m_radius * m_radius + mass * (1.0f / 12.0f) * (length * length);
	const float along = mass * 0.5f * m_radius * m_radius;
	switch (m_axis)
	{
	case 0:
		inertia = SlSimdMath::SlVec(along, across, across, 0.0f);
		break;
	case 2:
		inertia = SlSimdMath::SlVec(across, across, along, 0.0f);
		break;
	default:
		inertia = SlSimdMath::SlVec(across, along, across, 0.0f);
		break;
	}
}

// the end cap's rim point furthest along the direction (just the cap's centre when the direction
// runs along the axis)
void SlCollShapeCylinder::GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const
{
	const float x = direction.X();
	const float y = direction.Y();
	const float z = direction.Z();
	switch (m_axis)
	{
	case 0:
	{
		const float across = sqrtf(y * y + z * z);
		if (across != 0.0f)
		{
			const float scale = m_radius / across;
			vertex = SlSimdMath::SlVec((x < 0.0f ? -m_halfHeight : m_halfHeight), scale * y, scale * z, 0.0f);
		}
		else
		{
			vertex = SlSimdMath::SlVec((x < 0.0f ? -m_halfHeight : m_halfHeight), 0.0f, 0.0f, 0.0f);
		}
		break;
	}
	case 1:
	{
		const float across = sqrtf(x * x + z * z);
		if (across != 0.0f)
		{
			const float scale = m_radius / across;
			vertex = SlSimdMath::SlVec(scale * x, (y < 0.0f ? -m_halfHeight : m_halfHeight), scale * z, 0.0f);
		}
		else
		{
			vertex = SlSimdMath::SlVec(0.0f, (y < 0.0f ? -m_halfHeight : m_halfHeight), 0.0f, 0.0f);
		}
		break;
	}
	case 2:
	{
		const float across = sqrtf(x * x + y * y);
		if (across != 0.0f)
		{
			const float scale = m_radius / across;
			vertex = SlSimdMath::SlVec(scale * x, scale * y, (z < 0.0f ? -m_halfHeight : m_halfHeight), 0.0f);
		}
		else
		{
			vertex = SlSimdMath::SlVec(0.0f, 0.0f, (z < 0.0f ? -m_halfHeight : m_halfHeight), 0.0f);
		}
		break;
	}
	}
}
