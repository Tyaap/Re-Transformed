// One triangle of a concave shape, borrowed while it is tested: three corners (someone else's) and
// their material. No inertia of its own. Its bounds wait for corners to be set.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

void SlCollShapeTriangle::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	if (m_pVertices != 0)
	{
		SlCollShapeConvex::UpdateAABB(transform);
	}
}

void SlCollShapeTriangle::GetLocalInertia(float, SlSimdMath::SlVector4& inertia) const
{
	inertia.X() = 0.0f;
	inertia.Y() = 0.0f;
	inertia.Z() = 0.0f;
	inertia.W() = 0.0f;
}

unsigned int SlCollShapeTriangle::GetNumVerts() const
{
	return 3;
}

void SlCollShapeTriangle::GetLocalVertex(unsigned int index, SlSimdMath::SlVector4& vertex) const
{
	vertex = m_pVertices[index];
}

// the corner furthest along the direction (the first of equals)
void SlCollShapeTriangle::GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const
{
	using SlSimdMath::SlVec;
	const SlVec along(direction);
	const float d0 = SlSimdMath::Dot3(along, SlVec(m_pVertices[0])).X();
	const float d1 = SlSimdMath::Dot3(along, SlVec(m_pVertices[1])).X();
	const float d2 = SlSimdMath::Dot3(along, SlVec(m_pVertices[2])).X();
	unsigned int index;
	if (d1 > d0)
	{
		index = d2 > d1 ? 2 : 1;
	}
	else
	{
		index = d2 > d0 ? 2 : 0;
	}
	vertex = m_pVertices[index];
}
