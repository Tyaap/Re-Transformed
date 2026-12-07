// A convex shape against a concave one: the concave shape lists its triangles near the convex
// shape's bounds to a callback, which tests each as a triangle shape (in the concave's frame, with
// its flags) with the table's algorithm for the convex shape and a triangle.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

SlCollConcaveTriangleCallBack::~SlCollConcaveTriangleCallBack()
{
}

// the data's shapes become the convex shape (A) and the triangle (B); the algorithm is the
// table's for the pair, none when their flags rule it out
void SlCollConcaveTriangleCallBack::SetupForProcess()
{
	SlCollShape* const concave = m_data.m_info.m_pShapeB;
	SlCollShape* const convex = m_data.m_info.m_pShapeA;
	m_triangle.m_collisionFlags = concave->m_collisionFlags;
	m_triangle.m_collisionType = concave->m_collisionType;
	SlCollTriangleData none;      // no corners yet (the material words but the last are left as they come)
	none.m_pVertices = 0;
	none.m_material[3] = 0;
	m_triangle.SetTriangle(none);
	m_triangle.UpdateWorldTransform(concave->m_worldTransform);
	if ((convex->m_collisionFlags & m_triangle.m_collisionType) != 0 &&
		(convex->m_collisionType & m_triangle.m_collisionFlags) != 0)
	{
		m_pAlgorithm = m_data.m_pTable->m_table[convex->m_shapeType + m_triangle.m_shapeType * ::kSlCollisionAlgorithm_Kinds];
	}
	else
	{
		m_pAlgorithm = 0;
	}
	m_data.m_info.m_pShapeA = convex;
	m_data.m_info.m_pShapeB = &m_triangle;
}

void SlCollConcaveTriangleCallBack::ProcessTriangle(const SlCollTriangleData& triangle)
{
	if (m_pAlgorithm != 0)
	{
		m_triangle.SetTriangle(triangle);
		m_data.m_pResultInterface->m_pTriangle = &triangle;
		m_pAlgorithm->ProcessCollision(m_data);
		m_data.m_pResultInterface->m_pTriangle = 0;
	}
}

// the convex shape goes first (its object and id with it)
void SlCollisionAlgorithmConvexConcave::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	SlCollisionObject* objectA;
	SlCollisionObject* objectB;
	SlCollShape* convex;
	SlCollShape* concave;
	unsigned int idA;
	unsigned int idB;
	const unsigned int typeA = data.m_info.m_pShapeA->m_shapeType;
	if (typeA - SlCollShape::kShape_Mesh <= SlCollShape::kShape_Plane - SlCollShape::kShape_Mesh)
	{
		objectA = data.m_info.m_pObjectB;
		objectB = data.m_info.m_pObjectA;
		idA = data.m_info.m_idB;
		idB = data.m_info.m_idA;
		convex = data.m_info.m_pShapeB;
		concave = data.m_info.m_pShapeA;
	}
	else
	{
		objectA = data.m_info.m_pObjectA;
		objectB = data.m_info.m_pObjectB;
		idA = data.m_info.m_idA;
		idB = data.m_info.m_idB;
		convex = data.m_info.m_pShapeA;
		concave = data.m_info.m_pShapeB;
	}
	SlCollConcaveTriangleCallBack callback;
	callback.m_data.m_pTable = data.m_pTable;
	callback.m_data.m_pResultInterface = data.m_pResultInterface;
	callback.m_data.m_update = data.m_update;
	callback.m_data.m_info.m_pObjectA = objectA;
	callback.m_data.m_info.m_pObjectB = objectB;
	callback.m_data.m_info.m_idA = static_cast<unsigned short>(idA);
	callback.m_data.m_info.m_idB = static_cast<unsigned short>(idB);
	callback.m_data.m_info.m_pShapeA = convex;
	callback.m_data.m_info.m_pShapeB = concave;
	callback.SetupForProcess();
	static_cast<SlCollShapeConcave*>(concave)->ProcessTriangles(convex->m_aabb, callback, static_cast<unsigned short>(idB));
}
