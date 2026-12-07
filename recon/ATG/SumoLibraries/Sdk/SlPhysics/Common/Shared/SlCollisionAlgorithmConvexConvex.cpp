// Two convex shapes: GJK says whether they overlap; an overlap test only reports it, an update also
// hands on the direction between the two deepest points (when they are more than 1e-6 apart) and
// the points.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlCollisionGjkEpa.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

void SlCollisionAlgorithmConvexConvex::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	SlMinkowskiShapeDef shapes;
	shapes.SetShapes(data.m_info.m_pShapeA, data.m_info.m_pShapeB);
	SolveCollision(shapes, data);
}

void SlCollisionAlgorithmConvexConvex::SolveCollision(const SlMinkowskiShapeDef& shapes, const SlCollisionAlgorithmData& data) const
{
	SlCollisionGjkEpa::Results results;
	if (!SlCollisionGjkEpa::SolveOverlaps(shapes, results, data.m_update))
	{
		return;
	}
	if (data.m_update == 0)
	{
		SlCollisionResultInfo info;
		info.m_pObjectA = data.m_info.m_pObjectA;
		info.m_pObjectB = data.m_info.m_pObjectB;
		info.m_pShapeA = data.m_info.m_pShapeA;
		info.m_pShapeB = data.m_info.m_pShapeB;
		data.m_pResultInterface->AddOverlap(info);
		return;
	}
	if (results.m_distance > 1e-6f)
	{
		SlCollisionResultInfo info;
		info.m_pObjectA = data.m_info.m_pObjectA;
		info.m_pObjectB = data.m_info.m_pObjectB;
		info.m_pShapeA = data.m_info.m_pShapeA;
		info.m_pShapeB = data.m_info.m_pShapeB;
		SlSimdMath::SlVector4 normal;
		normal = SlSimdMath::Normalise3(SlSimdMath::SlVec(results.m_witnesses[1]) - SlSimdMath::SlVec(results.m_witnesses[0]));
		data.m_pResultInterface->AddPenetration(info, normal, results.m_witnesses[0], results.m_witnesses[1]);
	}
}
