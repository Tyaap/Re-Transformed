// SlCollShapeBox.cpp: split from SlCollShape.cpp (the Wii U object SlCollShapeBox holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// Boxes: half extents of 1 by default; the local bounds keep their negation and the extents again.
// Made from two corners, the centre comes back through the third argument.

SlCollShapeBox::SlCollShapeBox()
{
	m_shapeType = kShape_Box;
	SetHalfExtents(SlSimdMath::SlVector4(SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 0.0f)));
}

SlCollShapeBox* SlCollShapeBox::CreateBox(const SlSimdMath::SlVector4& minimum, const SlSimdMath::SlVector4& maximum, SlSimdMath::SlVector4& centre)
{
	using namespace SlSimdMath;
	// the centre built up in place: the minimum, plus the maximum, halved
	centre = SlVec(minimum);
	centre = SlVec(maximum) + SlVec(centre);
	centre = SlVec(centre) * SlVec(cHalf);
	SlVector4 half;
	half = SlVec(minimum) - SlVec(centre);
	return CreateBox(half);
}

SlCollShapeBox* SlCollShapeBox::CreateBox(const SlSimdMath::SlVector4& halfExtents)
{
	SlCollShapeBox* const box = SlPhysicsAllocator::Construct<SlCollShapeBox >();
	box->SetHalfExtents(halfExtents);
	return box;
}

void SlCollShapeBox::SetHalfExtents(const SlSimdMath::SlVector4& halfExtents)
{
	const SlSimdMath::SlVec half(halfExtents);
	m_halfExtents = half;
	m_localBounds.m_max = half;
	m_localBounds.m_min = SlSimdMath::SlVec(g_SlVector4_NegativeOne) * SlSimdMath::SlVec(m_halfExtents);
}

void SlCollShapeBox::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	const SlVec half(m_halfExtents);
	const SlVec x = SplatX(half) * Abs(SlVec(transform.row[0]));
	const SlVec y = SplatY(half) * Abs(SlVec(transform.row[1]));
	const SlVec z = SplatZ(half) * Abs(SlVec(transform.row[2]));
	m_aabb.Set(SlVec(transform.row[3]), x + y + z);
}

// corner index: bit 0 picks -x, bit 1 -y, bit 2 -z
void SlCollShapeBox::GetLocalVertex(unsigned int index, SlSimdMath::SlVector4& vertex) const
{
	const unsigned int bitX = index & 1;
	const unsigned int bitY = index >> 1 & 1;
	const unsigned int bitZ = index >> 2 & 1;
	vertex = SlSimdMath::SlVec(static_cast<float>(1 - bitX) * m_halfExtents.X() - static_cast<float>(bitX) * m_halfExtents.X(), static_cast<float>(1 - bitY) * m_halfExtents.Y() - static_cast<float>(bitY) * m_halfExtents.Y(), static_cast<float>(1 - bitZ) * m_halfExtents.Z() - static_cast<float>(bitZ) * m_halfExtents.Z(), 0.0f);
}

void SlCollShapeBox::GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const
{
	using namespace SlSimdMath;
	const float twelfth = mass / 12.0f;
	const SlVec size = SlVec::Splat(2.0f) * SlVec(m_halfExtents);
	SlSimdMath::SlVector4 side;
	side = size * size;
	inertia = SlSimdMath::SlVec(twelfth * (side.Y() + side.Z()), twelfth * (side.X() + side.Z()), twelfth * (side.Y() + side.X()), 0.0f);
}

// the corner furthest along the direction
void SlCollShapeBox::GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const
{
	const float z = direction.Z() >= 0.0f ? m_halfExtents.Z() : -m_halfExtents.Z();
	const float y = direction.Y() >= 0.0f ? m_halfExtents.Y() : -m_halfExtents.Y();
	const float x = direction.X() >= 0.0f ? m_halfExtents.X() : -m_halfExtents.X();
	vertex = SlSimdMath::SlVec(x, y, z, 0.0f);
}
