// A phantom collides with nothing: the sweep and prune tells it which objects overlap it (its pair
// manager), and checking its pairs runs the collision algorithm of each shape pair that may
// collide with itself as the result interface. What the algorithms find goes to the two objects'
// listeners; a penetration also leaves its contact point in the phantom's result. A phantom
// without a shape is in the sweep and prune by its own bounds.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include <malloc.h>
#include <string.h>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

SlCollisionPhantom::SlCollisionPhantom()
{
	SetActive(false);
	SetName("SlCollisionPhantom");
	m_typeFlags |= kType_Phantom;
	m_debugColour = SlColourStatic<SlColourRGBA>::YELLOW.m_packed;
	m_sapHandle = SlCollShape::kNoSAPHandle;
	m_aabb.Set(SlSimdMath::SlVec(g_SlVector4_Zero), SlSimdMath::SlVec(g_SlVector4_Zero));
	m_collisionType = 0xFFFFFFFF;
	m_collisionFlags = 0xFFFFFFFF;
	m_spare = 0;
}

// the result's points, the pair manager and the collision object go with their members and base
SlCollisionPhantom::~SlCollisionPhantom()
{
}

// the pairs the sweep and prune found for the phantom, each run through the collision algorithm of
// the two shapes when their collision types and flags let them collide
void SlCollisionPhantom::InternalCheckPairs(unsigned int update)
{
	if (m_pWorld == 0)
	{
		return;
	}
	SetActive(true);
	SlCollShape* const shape = m_pShape;
	if (shape == 0)
	{
		return;
	}
	m_pWorld->m_pSAP->Lock();
	const unsigned int count = m_pairs.m_numPairs;
	SlCollisionPair* const pairs = static_cast<SlCollisionPair*>(_alloca(count * sizeof(SlCollisionPair)));
	for (unsigned int i = 0; i < count; ++i)
	{
		pairs[i] = m_pairs.m_pPairs[i];
	}
	m_pWorld->m_pSAP->Unlock();

	SlCollisionAlgorithmTable* const algorithms = m_pWorld->m_pAlgorithmTable;
	for (unsigned int i = 0; i < count; ++i)
	{
		const SlCollisionPair& pair = pairs[i];
		SlCollisionObject* other;
		unsigned short ownId;
		unsigned short otherId;
		if (pair.m_pObjectA == this)
		{
			other = static_cast<SlCollisionObject*>(pair.m_pObjectB);
			ownId = pair.m_idA;
			otherId = pair.m_idB;
		}
		else
		{
			other = static_cast<SlCollisionObject*>(pair.m_pObjectA);
			ownId = pair.m_idB;
			otherId = pair.m_idA;
		}
		if ((other->m_typeFlags & kType_CollisionObject) == 0 || (other->m_stateFlags & kState_Active) == 0)
		{
			continue;
		}
		SlCollShape* const otherShape = other->m_pShape;
		if (otherShape == 0 || (shape->m_collisionType & otherShape->m_collisionFlags) == 0 || (shape->m_collisionFlags & otherShape->m_collisionType) == 0)
		{
			continue;
		}
		const SlCollisionAlgorithm* const algorithm = algorithms->m_table[otherShape->m_shapeType + shape->m_shapeType * ::kSlCollisionAlgorithm_Kinds];
		if (algorithm == 0)
		{
			continue;
		}
		SlCollisionAlgorithmData data;
		data.m_info.m_pObjectA = this;
		data.m_info.m_pObjectB = other;
		data.m_info.m_pShapeA = shape;
		data.m_info.m_pShapeB = otherShape;
		data.m_info.m_idA = ownId;
		data.m_info.m_idB = otherId;
		data.m_pTable = algorithms;
		data.m_pResultInterface = this;
		data.m_update = update;
		algorithm->ProcessCollision(data);
	}
}

// the collision object's part; a shaped phantom leaves its own sweep and prune object, a shapeless
// one in a world joins (or leaves) the sweep and prune by its bounds. The pair table is sized again.
void SlCollisionPhantom::UpdateSAPVisibility(unsigned int visible)
{
	SlCollisionObject::UpdateSAPVisibility(visible);
	SlCollShape* const shape = m_pShape;
	if (shape != 0 && m_pWorld != 0 && m_sapHandle != SlCollShape::kNoSAPHandle)
	{
		m_pWorld->m_pSAP->RemoveObject(m_sapHandle);
		m_sapHandle = SlCollShape::kNoSAPHandle;
	}
	if (m_pWorld != 0 && shape == 0)
	{
		if (visible != 0)
		{
			if (m_sapHandle == SlCollShape::kNoSAPHandle)
			{
				m_sapHandle = m_pWorld->m_pSAP->AddObject(&m_aabb, this);
			}
		}
		else if (m_sapHandle != SlCollShape::kNoSAPHandle)
		{
			m_pWorld->m_pSAP->RemoveObject(m_sapHandle);
			m_sapHandle = SlCollShape::kNoSAPHandle;
		}
	}
	m_pairs.Consolidate(0x10);
}

void SlCollisionPhantom::AddOverlap(const SlCollisionResultInfo& info)
{
	if (info.m_pObjectA->m_pListener != 0)
	{
		info.m_pObjectA->m_pListener->OnAddResult(info);
	}
	if (info.m_pObjectB->m_pListener != 0)
	{
		info.m_pObjectB->m_pListener->OnAddResult(info);
	}
}

// the contact worked out into the result between the two objects; the listeners told; the point
// added to the result for the second object (the result emptied again afterwards)
void SlCollisionPhantom::AddPenetration(const SlCollisionResultInfo& info, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB)
{
	SlCollisionObject* const objectA = info.m_pObjectA;
	SlCollisionObject* const objectB = info.m_pObjectB;
	SlCollisionResult& result = m_result;
	result.m_points.m_count = 0;
	result.m_points.Reserve(4);
	result.m_pObjectA = objectA;
	result.m_pObjectB = objectB;
	SlCollisionPointContact contact;
	contact.m_material[3] = 0;
	contact.m_onTriangle = 0;
	GenerateContactInfo(contact, result, normal, pointA, pointB);
	if (info.m_pObjectA->m_pListener != 0)
	{
		info.m_pObjectA->m_pListener->OnAddResult(info);
	}
	if (info.m_pObjectB->m_pListener != 0)
	{
		info.m_pObjectB->m_pListener->OnAddResult(info);
	}
	result.AddNewPoint(info.m_pObjectB, contact);
	m_result.m_points.m_count = 0;
}

// a pair the sweep and prune found for the phantom joins its pairs, unless the other is a collision
// object (not a ray) whose collision type and flags do not meet the phantom's (its shape's when it
// has one; a shapeless phantom's own)
void SlCollisionPhantom::AddCollisionPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB)
{
	SlSAPObject* const otherObject = objectA == this ? objectB : objectA;
	if ((otherObject->m_typeFlags & kType_CollisionObject) != 0 && (otherObject->m_typeFlags & kType_Ray) == 0)
	{
		const SlCollisionObject* const other = static_cast<const SlCollisionObject*>(otherObject);
		unsigned int ownType = m_collisionType;
		unsigned int ownFlags = m_collisionFlags;
		if (m_pShape != 0)
		{
			ownType = m_pShape->m_collisionType;
			ownFlags = m_pShape->m_collisionFlags;
		}
		unsigned int otherType = 0;
		unsigned int otherFlags = 0;
		if (other->m_pShape != 0)
		{
			otherType = other->m_pShape->m_collisionType;
			otherFlags = other->m_pShape->m_collisionFlags;
		}
		else if ((other->m_typeFlags & kType_Phantom) != 0)
		{
			const SlCollisionPhantom* const phantom = static_cast<const SlCollisionPhantom*>(other);
			otherType = phantom->m_collisionType;
			otherFlags = phantom->m_collisionFlags;
		}
		if ((ownType & otherFlags) == 0 || (ownFlags & otherType) == 0)
		{
			return;
		}
	}
	m_pairs.AddCollisionPair(idA, idB, objectA, objectB);
}

// The contact from what the narrow phase found. With a triangle at hand the normal is the triangle's,
// taken into world space by the object with the mesh or plane shape (pointing away from that object
// when it is the first), and the triangle goes along in world space. The third material word stays
// as it was without a triangle.
void SlCollisionResultInterface::GenerateContactInfo(SlCollisionPointContact& contact, SlCollisionResult& result, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB)
{
	using SlSimdMath::SlVec;
	contact.m_pointA = pointA;
	contact.m_pointB = pointB;
	const SlCollTriangleData* const triangle = m_pTriangle;
	if (triangle != 0)
	{
		contact.m_material[0] = triangle->m_material[0];
		contact.m_material[1] = triangle->m_material[1];
		contact.m_material[2] = triangle->m_material[2];
		contact.m_material[3] = triangle->m_material[3];
		const SlSimdMath::SlVector4* const vertices = triangle->m_pVertices;
		const SlVec first(&vertices[0].X());
		const SlVec local = SlSimdMath::Normalise3(SlSimdMath::Cross3(SlVec(vertices[1]) - first, SlVec(vertices[2]) - first));
		SlCollisionObject* object = result.m_pObjectA;
		if (object->m_pShape->m_shapeType - SlCollShape::kShape_Mesh > SlCollShape::kShape_Plane - SlCollShape::kShape_Mesh)
		{
			object = result.m_pObjectB;
		}
		SlSimdMath::TransformNormal(local, object->m_worldTransform).Store(&contact.m_normal.X());
		if (result.m_pObjectA == object)
		{
			(SlVec(contact.m_normal) * SlSimdMath::SlVec(g_SlVector4_NegativeOne)).Store(&contact.m_normal.X());
		}
		if (triangle->m_pVertices != 0)
		{
			const SlSimdMath::SlMat transform(object->m_worldTransform);
			contact.m_triangle[0] = triangle->m_pVertices[0];
			contact.m_triangle[1] = triangle->m_pVertices[1];
			contact.m_triangle[2] = triangle->m_pVertices[2];
			for (int i = 0; i < 3; ++i)
			{
				SlSimdMath::TransformPoint(SlVec(contact.m_triangle[i]), transform).Store(&contact.m_triangle[i].X());
			}
			contact.m_onTriangle = 1;
		}
	}
	else
	{
		contact.m_material[0] = 0;
		contact.m_material[1] = 0;
		contact.m_normal = normal;
		contact.m_material[3] = 0;
		contact.m_onTriangle = 0;
	}
	const SlVec unit = SlSimdMath::Normalise3(SlVec(contact.m_normal));
	unit.Store(&contact.m_normal.X());
	contact.m_depth = SlSimdMath::Dot3(SlVec(contact.m_pointB) - SlVec(contact.m_pointA), unit).X();
}
