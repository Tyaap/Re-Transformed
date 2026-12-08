// Box against box: the table's convex against convex algorithm (GJK) does the work.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"

SlCollisionAlgorithmBoxBox::SlCollisionAlgorithmBoxBox()
{
}

void SlCollisionAlgorithmBoxBox::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	data.m_pTable->m_algorithms[SlCollisionAlgorithmTable::kAlgorithm_ConvexConvex]->ProcessCollision(data);
}
