// A collision object: its world transform, the shape's transform (the world transform moved by the
// shape's offset, kept orthonormal), the shape (made by the physics allocator, freed with the
// object) and the listener. In a collision world, the shape is the object's presence in the world's
// sweep and prune.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlCollisionWorldClasses.h"
#include "SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include <math.h>

class SlCollisionListener;

SlCollisionObject::SlCollisionObject()
{
	m_worldTransform = g_SlMatrix4_Identity;
	m_shapeTransform = g_SlMatrix4_Identity;
	m_shapeOffset = g_SlVector4_Zero;
	m_typeFlags |= kType_CollisionObject;
	m_pShape = 0;
	m_pListener = 0;
}

// out of the broad phase, the shape freed (SetShape(0), the listener cleared; SetShape's hiding call stays
// a call through the vtable the destructor stored)
SlCollisionObject::~SlCollisionObject()
{
	SetShape(0);
	m_pListener = 0;
}

// SetWorldTransform: the shape follows; its transform is the world transform, moved by the shape's
// offset when that is not (within 0.001) zero, re-orthonormalised (side and up normalised, forward
// side x up, up forward x side); the sweep and prune is told when in a world.
void SlCollisionObject::SetWorldTransform(const SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	if (&matrix != &m_worldTransform)
	{
		CopyMatrix(m_worldTransform, matrix);
	}
	if (m_pShape == 0)
	{
		return;
	}
	m_pShape->UpdateWorldTransform(m_worldTransform);
	const SlVec offset(m_shapeOffset);
	if ((MoveMask(CmpLe(AndNot(SignMask(), offset - SlVec(g_SlVector4_Zero)), SlVec(cEpsilon))) & 7) != 7)
	{
		Multiply(SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SetW(offset, SlVec(g_SlVector4_WAxis))), SlMat(m_worldTransform)).Store(m_shapeTransform);
	}
	else
	{
		CopyMatrix(m_shapeTransform, m_worldTransform);
	}
	Normalise3(SlVec(m_shapeTransform.row[0])).Store(m_shapeTransform.row[0]);
	Normalise3(SlVec(m_shapeTransform.row[1])).Store(m_shapeTransform.row[1]);
	Cross3(SlVec(m_shapeTransform.row[0]), SlVec(m_shapeTransform.row[1])).Store(m_shapeTransform.row[2]);
	Cross3(SlVec(m_shapeTransform.row[2]), SlVec(m_shapeTransform.row[0])).Store(m_shapeTransform.row[1]);
	if (m_pWorld != 0)
	{
		m_pShape->UpdateSAP(*m_pWorld->m_pSAP);
	}
}

// UpdateSAPVisibility: in a world with a shape, shown means the transform re-applied and the shape
// added to the sweep and prune; hidden means it removed and the object's pending results dropped
void SlCollisionObject::UpdateSAPVisibility(unsigned int visible)
{
	SlCollShape* const shape = m_pShape;
	if (m_pWorld != 0 && shape != 0)
	{
		if (visible != 0)
		{
			SetWorldTransform(m_worldTransform);
			shape->AddSAP(*m_pWorld->m_pSAP, this);
		}
		else
		{
			shape->RemoveSAP(*m_pWorld->m_pSAP);
			m_pWorld->m_pResultPairManager->RemoveResult(this);
		}
	}
	SlCollisionObjectBase::UpdateSAPVisibility(visible);
}

// SetShape: hidden, the old shape freed, the new one taken and shown again
void SlCollisionObject::SetShape(SlCollShape* shape)
{
	UpdateSAPVisibility(0);
	if (m_pShape != 0)
	{
		SlPhysicsAllocator::Destruct(m_pShape);
		m_pShape = 0;
	}
	m_pShape = shape;
	if (shape != 0)
	{
		UpdateSAPVisibility(1);
	}
}

void SlCollisionObject::SetCollisionListener(SlCollisionListener* listener)
{
	m_pListener = listener;
}
