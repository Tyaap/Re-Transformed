// The time until two things moving along a line meet: the gap between their positions over
// their closing speed (none when they already meet, never (FLT_MAX) when they move together).
#include "SlMemory/Common/SlMemory.h"
#include "NavMaths.h"
#include <float.h>
#include <math.h>

float NavMaths::LinearClosestApproach(float position0, float speed0, float position1, float speed1)
{
	const float gap = position1 - position0;
	const float closing = speed1 - speed0;
	if (fabsf(closing) < 1e-5f)
	{
		return gap == 0.0f ? 0.0f : FLT_MAX;
	}
	return -(gap / closing);
}
