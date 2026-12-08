#include "SlMemory/Common/SlMemory.h"
#include "SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

// The optimised concave shape (the mesh shapes' part): its triangle cache starts with room for 16.
// Destroying it frees the cache.
SlCollShapeOptimisedConcave::SlCollShapeOptimisedConcave()
{
	m_cachedTriangles.Reserve(16);
}

SlCollShapeOptimisedConcave::~SlCollShapeOptimisedConcave()
{
}
