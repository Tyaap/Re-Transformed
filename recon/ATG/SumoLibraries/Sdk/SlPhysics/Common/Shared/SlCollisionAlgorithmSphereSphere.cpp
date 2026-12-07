// Two spheres: they touch when their centres are no further apart than the two radii. An overlap
// test reports the overlap; an update reports the penetration along the line between the centres
// (from B to A), with the deepest point of each sphere along it.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

void SlCollisionAlgorithmSphereSphere::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	using SlSimdMath::SlVec;
	const SlCollShapeSphere* const sphereA = static_cast<const SlCollShapeSphere*>(data.m_info.m_pShapeA);
	const SlCollShapeSphere* const sphereB = static_cast<const SlCollShapeSphere*>(data.m_info.m_pShapeB);
	const SlVec centreA(sphereA->m_worldTransform.row[3]);
	const float radiusA = sphereA->m_radius;
	const SlVec centreB(sphereB->m_worldTransform.row[3]);
	const float radiusB = sphereB->m_radius;
	const SlVec offset = centreA - centreB;
	const float distance = SlSimdMath::Sqrt(SlSimdMath::Dot3(offset, offset)).X();
	const float separation = distance - (radiusA + radiusB);
	if (!(separation <= 0.0f))
	{
		return;
	}
	SlCollisionResultInfo info;
	info.m_pObjectA = data.m_info.m_pObjectA;
	info.m_pObjectB = data.m_info.m_pObjectB;
	if (data.m_update == 0)
	{
		info.m_pShapeA = data.m_info.m_pShapeA;
		info.m_pShapeB = data.m_info.m_pShapeB;
		data.m_pResultInterface->AddOverlap(info);
		return;
	}
	SlSimdMath::SlVector4 normal;
	SlSimdMath::SlVector4 pointA;
	SlSimdMath::SlVector4 pointB;
	const SlVec direction = SlSimdMath::Normalise3(offset);
	pointA = -radiusA * direction + centreA;
	pointB = radiusB * direction + centreB;
	normal = direction;
	info.m_pShapeA = data.m_info.m_pShapeA;
	info.m_pShapeB = data.m_info.m_pShapeB;
	data.m_pResultInterface->AddPenetration(info, normal, pointA, pointB);
}
