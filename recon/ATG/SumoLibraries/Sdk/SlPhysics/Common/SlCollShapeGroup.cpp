// SlCollShapeGroup.cpp: split from SlCollShape.cpp (the Wii U object SlCollShapeGroup holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// Groups: the children (each with its transform in the group and its own sweep and prune object)
// and the group's bounds, as corners and as a local box.

SlCollShapeGroup::SlCollShapeGroup()
{
	m_localAABB.m_centre = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
	m_localAABB.m_extent = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);
	m_boundsMin = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);
	m_boundsMax = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);
	m_shapeType = kShape_Group;
}

// the children are deleted and freed, then the list
SlCollShapeGroup::~SlCollShapeGroup()
{
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		SlCollShape* const child = m_children[i].m_pShape;
		if (child != 0)
		{
			child->~SlCollShape();
			SlPhysicsAllocator::ms_pFreeFunc(child);
		}
	}
}

void SlCollShapeGroup::SetAllShapesMaterialProperties(float restitution, float friction)
{
	m_friction = friction;
	m_restitution = restitution;
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		m_children[i].m_pShape->SetAllShapesMaterialProperties(restitution, friction);
	}
}

void SlCollShapeGroup::SetAllShapesCollisionType(unsigned int type)
{
	m_collisionType = type;
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		m_children[i].m_pShape->SetAllShapesCollisionType(type);
	}
}

void SlCollShapeGroup::SetAllShapesCollisionFlags(unsigned int flags)
{
	m_collisionFlags = flags;
	for (unsigned int i = 0; i < m_children.m_count; ++i)
	{
		m_children[i].m_pShape->SetAllShapesCollisionFlags(flags);
	}
}

// a child added with its transform (the translation's w forced to 1): the child takes the
// transform, has no sweep and prune object yet, and the group's bounds grow over the child's
void SlCollShapeGroup::AddShape(const SlSimdMath::SlMatrix4& transform, SlCollShape* shape)
{
	using namespace SlSimdMath;
	if (m_children.m_capacity == 0)
	{
		m_children.Reserve(1);
	}
	const unsigned int slot = AddChildSlot(m_children);
	m_children[slot].m_pShape = shape;
	SlSimdMath::CopyMatrix(m_children[slot].m_transform, transform);
	SetW(SlVec(m_children[slot].m_transform.row[3]), SlVec(g_SlVector4_One)).Store(m_children[slot].m_transform.row[3]);
	m_children[slot].m_pShape->UpdateAABB(transform);
	m_children[slot].m_sapHandle = kNoSAPHandle;

	const SlCollShape* const added = m_children[slot].m_pShape;
	const SlVec centre(added->m_aabb.m_centre);
	const SlVec low = centre - SlVec(added->m_aabb.m_extent);
	const SlVec high = centre + SlVec(added->m_aabb.m_extent);
	if (m_children.m_count > 1)
	{
		m_boundsMin = Min(SlVec(m_boundsMin), low);
		m_boundsMax = Max(SlVec(m_boundsMax), high);
	}
	else
	{
		m_boundsMin = low;
		m_boundsMax = high;
	}
	SlVector4& localCentre = m_localAABB.m_centre;
	localCentre = SlVec(m_boundsMax) + SlVec(m_boundsMin);
	localCentre = SlSimdMath::SlVec(localCentre) * SlVec(cHalf);
	m_localAABB.m_extent = SlVec(m_boundsMax) - SlVec(m_boundsMin);
	m_localAABB.m_extent = SlVec(cHalf) * SlVec(m_localAABB.m_extent);
}

// each child moves to its own transform times the group's, the group keeps the transform and
// refits its bounds
void SlCollShapeGroup::UpdateWorldTransform(const SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	for (unsigned int c = 0; c < m_children.m_count; ++c)
	{
		SlMatrix4 world;
		MultiplyStored(m_children[c].m_transform, transform).Store(&world.row[0].X());
		m_children[c].m_pShape->UpdateWorldTransform(world);
	}
	SlCollShape::UpdateWorldTransform(transform);
}

// the group's local box carried into the world
void SlCollShapeGroup::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	const SlVec half(m_localAABB.m_extent);
	const SlVec across = SplatX(half) * Abs(SlVec(transform.row[0])) + SplatY(half) * Abs(SlVec(transform.row[1]));
	m_aabb.Set(TransformPoint(SlVec(m_localAABB.m_centre), transform), SplatZ(half) * Abs(SlVec(transform.row[2])) + across);
}

// as a box of the group's extent
void SlCollShapeGroup::GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const
{
	using namespace SlSimdMath;
	const float twelfth = mass / 12.0f;
	const SlVec size = SlVec::Splat(2.0f) * SlVec(m_localAABB.m_extent);
	SlSimdMath::SlVector4 side;
	side = size * size;
	inertia = SlSimdMath::SlVec(twelfth * (side.Y() + side.Z()), twelfth * (side.X() + side.Z()), twelfth * (side.Y() + side.X()), 0.0f);
}

void SlCollShapeGroup::UpdateSAP(SlCollisionSweepAndPrune& sap)
{
	for (unsigned int c = 0; c < m_children.m_count; ++c)
	{
		const SlCollShapeGroupChild& child = m_children[c];
		if (child.m_sapHandle != kNoSAPHandle)
		{
			sap.UpdateObject(&child.m_pShape->m_aabb, child.m_sapHandle);
		}
	}
}

// every child without a sweep and prune object joins with its own bounds
void SlCollShapeGroup::AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object)
{
	for (unsigned int c = 0; c < m_children.m_count; ++c)
	{
		SlCollShapeGroupChild& child = m_children[c];
		if (child.m_sapHandle == kNoSAPHandle)
		{
			child.m_sapHandle = sap.AddObject(&child.m_pShape->m_aabb, object);
		}
	}
}

void SlCollShapeGroup::RemoveSAP(SlCollisionSweepAndPrune& sap)
{
	for (unsigned int c = 0; c < m_children.m_count; ++c)
	{
		SlCollShapeGroupChild& child = m_children[c];
		if (child.m_sapHandle != kNoSAPHandle)
		{
			sap.RemoveObject(child.m_sapHandle);
			child.m_sapHandle = kNoSAPHandle;
		}
	}
}
