// The shape base: identity transforms, empty bounds, no sweep and prune object, restitution 0.15 and
// friction 0.45, colliding with everything as collision type 1. Taking a world transform marks
// the inverse stale and refits the bounds (centre: the translation; extent: the shape's half sizes
// through the absolute rotation). A shape joins the sweep and prune once, with its bounds.
// SetAllShapesCollisionType's own body is the same code as an unrelated setter.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// The shape base

SlCollShape::SlCollShape()
{
	using namespace SlSimdMath;
	m_restitution = 0.15f;
	m_friction = 0.45f;
	m_collisionFlags = 0xFFFFFFFF;
	m_collisionType = 1;
	m_inverseDirty = 0;
	m_sapHandle = kNoSAPHandle;
	SlMat::Identity().Store(m_worldTransform);
	SlMat::Identity().Store(m_inverseWorldTransform);
	m_aabb.Set(SlVec(g_SlVector4_Zero), SlVec(g_SlVector4_Zero));
}

void SlCollShape::UpdateWorldTransform(const SlSimdMath::SlMatrix4& transform)
{
	SlSimdMath::CopyMatrix(m_worldTransform, transform);
	m_inverseDirty = 1;
	UpdateAABB(transform);
}

void SlCollShape::UpdateSAP(SlCollisionSweepAndPrune& sap)
{
	if (m_sapHandle != kNoSAPHandle)
	{
		sap.UpdateObject(&m_aabb, m_sapHandle);
	}
}

void SlCollShape::AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object)
{
	if (m_sapHandle == kNoSAPHandle)
	{
		m_sapHandle = sap.AddObject(&m_aabb, object);
	}
}

void SlCollShape::RemoveSAP(SlCollisionSweepAndPrune& sap)
{
	if (m_sapHandle != kNoSAPHandle)
	{
		sap.RemoveObject(m_sapHandle);
		m_sapHandle = kNoSAPHandle;
	}
}

void SlCollShape::SetAllShapesMaterialProperties(float restitution, float friction)
{
	m_friction = friction;
	m_restitution = restitution;
}

void SlCollShape::SetAllShapesCollisionType(unsigned int type)
{
	m_collisionType = type;
}

void SlCollShape::SetAllShapesCollisionFlags(unsigned int flags)
{
	m_collisionFlags = flags;
}

template SlCollShapeBox* SlPhysicsAllocator::Construct<SlCollShapeBox >();

template SlCollShapeGroup* SlPhysicsAllocator::Construct<SlCollShapeGroup >();

// room for at least the given number of children (the list moved to a bigger block)
void SlCollShapeGroup::ReserveChildren(SlCoreArray<SlCollShapeGroupChild >& children, unsigned int count)
{
	children.Reserve(count);
}

// a new child at the end (the list starts at 32 and doubles); its index comes back
unsigned int SlCollShapeGroup::AddChildSlot(SlCoreArray<SlCollShapeGroupChild >& children)
{
	if (children.m_capacity == 0)
	{
		children.Reserve(0x20);
	}
	else if (children.m_count >= children.m_capacity)
	{
		ReserveChildren(children, children.m_capacity * 2);
	}
	++children.m_count;
	return children.m_count - 1;
}

// A physics array of words with room for at least the count (the PC passes the array in ESI)

void SlPhysicsArray_Reserve(void* array, unsigned int capacity)
{
	static_cast<SlCoreArray<unsigned int>*>(array)->Reserve(capacity);
}
