// A convex shape's world bounds: its corners carried into the world, the box around them as a
// centre and an extent.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMaths/Common/SlSimd.h"

void SlCollShapeConvex::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using SlSimdMath::SlVec;
	// not in the original: with no corner the box is a point at the shape's place, not what the stack held
	SlSimdMath::SlVector4 minimum = transform.row[3];
	SlSimdMath::SlVector4 maximum = transform.row[3];
	for (unsigned int i = 0; i < GetNumVerts(); ++i)
	{
		SlSimdMath::SlVector4 vertex;
		GetLocalVertex(i, vertex);
		vertex = SlSimdMath::TransformPoint(SlVec(vertex.m), transform);
		if (i == 0)
		{
			minimum = vertex;
			maximum = vertex;
		}
		else
		{
			minimum = SlSimdMath::Min(SlVec(minimum.m), SlVec(vertex.m));
			maximum = SlSimdMath::Max(SlVec(maximum.m), SlVec(vertex.m));
		}
	}
	const SlVec low(minimum.m);
	const SlVec high(maximum.m);
	const SlVec sum = high + low;
	sum.Store(m_aabb.m_centre);
	(sum * SlSimdMath::SlVec(SlSimdMath::cHalf)).Store(m_aabb.m_centre);
	(high - low).Store(m_aabb.m_extent);
	(SlSimdMath::SlVec(SlSimdMath::cHalf) * SlVec(m_aabb.m_extent)).Store(m_aabb.m_extent);
}
