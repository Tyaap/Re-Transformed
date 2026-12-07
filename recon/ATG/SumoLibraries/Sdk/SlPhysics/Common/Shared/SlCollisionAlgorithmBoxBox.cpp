// Two boxes: the PC hands them to the table's convex pair algorithm (GJK) rather than a box test
// of its own.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

SlCollisionAlgorithmBoxBox::SlCollisionAlgorithmBoxBox()
{
}

void SlCollisionAlgorithmBoxBox::ProcessCollision(const SlCollisionAlgorithmData& data) const
{
	data.m_pTable->m_algorithms[SlCollisionAlgorithmTable::kAlgorithm_ConvexConvex]->ProcessCollision(data);
}
