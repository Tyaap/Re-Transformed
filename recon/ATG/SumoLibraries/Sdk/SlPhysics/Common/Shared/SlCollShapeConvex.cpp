// A convex shape's world bounds: its corners carried into the world, the box around them as a
// centre and an extent. Shapes with no corners to list (none) are left with an empty box.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

void SlCollShapeConvex::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using SlSimdMath::SlVec;
	SlSimdMath::SlVector4 minimum;
	SlSimdMath::SlVector4 maximum;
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
