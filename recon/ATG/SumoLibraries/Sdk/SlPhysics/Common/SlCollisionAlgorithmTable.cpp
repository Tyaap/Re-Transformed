// The algorithms' base (its destructor, then the pure ProcessCollision).
// The table makes one object of each algorithm and hands them out by the two shapes' kinds (box 0,
// triangle 1, sphere 2, cylinder 3, mesh 4, plane 5, group 6): the box/triangle, sphere/triangle,
// box/box and sphere/sphere pairs have their own tests, the other convex pairs (kinds below 4) the
// general convex one, a convex shape against a mesh or plane the concave one, anything against a
// group the group one, and the rest none (as is plane against plane).
#include "SlMemory/Common/SlMemory.h"
#include "SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

SlCollisionAlgorithm::~SlCollisionAlgorithm()
{
}

SlCollisionAlgorithmTable::SlCollisionAlgorithmTable()
{
	m_algorithms[kAlgorithm_ConvexConvex] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmConvexConvex>();
	m_algorithms[kAlgorithm_ConvexConcave] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmConvexConcave>();
	m_algorithms[kAlgorithm_Group] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmGroup>();
	m_algorithms[kAlgorithm_TriangleBox] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmTriangleBox>();
	m_algorithms[kAlgorithm_BoxBox] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmBoxBox>();
	m_algorithms[kAlgorithm_SphereSphere] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmSphereSphere>();
	m_algorithms[kAlgorithm_SphereTriangle] = SlPhysicsAllocator::Construct<SlCollisionAlgorithmSphereTriangle>();
	for (unsigned int kindB = 0; kindB < kSlCollisionAlgorithm_Kinds; ++kindB)
	{
		for (unsigned int kindA = 0; kindA < kSlCollisionAlgorithm_Kinds; ++kindA)
		{
			if ((kindB == SlCollShape::kShape_Box && kindA == SlCollShape::kShape_Triangle) || (kindA == SlCollShape::kShape_Box && kindB == SlCollShape::kShape_Triangle))
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_TriangleBox];
			}
			else if ((kindB == SlCollShape::kShape_Sphere && kindA == SlCollShape::kShape_Triangle) ||
				(kindA == SlCollShape::kShape_Sphere && kindB == SlCollShape::kShape_Triangle))
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_SphereTriangle];
			}
			else if (kindB == SlCollShape::kShape_Box && kindA == SlCollShape::kShape_Box)
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_BoxBox];
			}
			else if (kindB == SlCollShape::kShape_Sphere && kindA == SlCollShape::kShape_Sphere)
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_SphereSphere];
			}
			else if (kindB < 4 && kindA < 4)
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_ConvexConvex];
			}
			else if ((kindB < 4 && kindA - 4 <= 1) || (kindB - 4 <= 1 && kindA < 4))
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_ConvexConcave];
			}
			else if (kindB == SlCollShape::kShape_Group || kindA == SlCollShape::kShape_Group)
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = m_algorithms[kAlgorithm_Group];
			}
			else
			{
				m_table[kindA + kindB * kSlCollisionAlgorithm_Kinds] = 0;
			}
		}
	}
	m_table[SlCollShape::kShape_Plane + SlCollShape::kShape_Plane * kSlCollisionAlgorithm_Kinds] = 0;
}

SlCollisionAlgorithmTable::~SlCollisionAlgorithmTable()
{
	for (int i = 0; i < kNumAlgorithms; ++i)
	{
		SlPhysicsAllocator::Destruct(m_algorithms[i]);
	}
}
