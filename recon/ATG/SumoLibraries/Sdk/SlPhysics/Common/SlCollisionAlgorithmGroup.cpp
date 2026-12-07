// A group against another shape: the group's object goes first, then each child the other shape's
// flags accept (both ways) is handed, with the other shape, to the table's algorithm for the pair.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

void SlCollisionAlgorithmGroup::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	const SlCollShapeGroup* group;
	const SlCollShape* other;
	SlCollisionAlgorithmData child;
	unsigned int idA;
	unsigned int idB;
	if (data.m_info.m_pShapeA->m_shapeType == SlCollShape::kShape_Group)
	{
		child.m_info.m_pObjectA = data.m_info.m_pObjectA;
		child.m_info.m_pObjectB = data.m_info.m_pObjectB;
		idA = data.m_info.m_idA;
		idB = data.m_info.m_idB;
		group = static_cast<const SlCollShapeGroup*>(data.m_info.m_pShapeA);
		other = data.m_info.m_pShapeB;
	}
	else
	{
		child.m_info.m_pObjectA = data.m_info.m_pObjectB;
		child.m_info.m_pObjectB = data.m_info.m_pObjectA;
		idA = data.m_info.m_idB;
		idB = data.m_info.m_idA;
		group = static_cast<const SlCollShapeGroup*>(data.m_info.m_pShapeB);
		other = data.m_info.m_pShapeA;
	}
	child.m_pTable = data.m_pTable;
	child.m_pResultInterface = data.m_pResultInterface;
	child.m_update = data.m_update;
	child.m_info.m_idA = static_cast<unsigned short>(idA);
	child.m_info.m_idB = static_cast<unsigned short>(idB);
	for (unsigned int i = 0; i < group->m_children.m_count; ++i)
	{
		SlCollShape* const shape = group->m_children.m_pData[i].m_pShape;
		child.m_info.m_pShapeA = shape;
		child.m_info.m_pShapeB = const_cast<SlCollShape*>(other);
		if ((shape->m_collisionType & other->m_collisionFlags) != 0 &&
			(shape->m_collisionFlags & other->m_collisionType) != 0)
		{
			const SlCollisionAlgorithm* const algorithm =
				child.m_pTable->m_table[other->m_shapeType + shape->m_shapeType * ::kSlCollisionAlgorithm_Kinds];
			if (algorithm != 0)
			{
				algorithm->ProcessCollision(child);
			}
		}
	}
}
