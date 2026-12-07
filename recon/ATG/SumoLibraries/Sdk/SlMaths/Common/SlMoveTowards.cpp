// Moves a value towards a target by at most the step, without overshooting.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

void SlMoveTowards(float* value, float target, float step)
{
	if (*value < target)
	{
		const float moved = *value + step;
		*value = moved;
		if (target < moved)
		{
			*value = target;
		}
	}
	else if (target < *value)
	{
		const float moved = *value - step;
		*value = moved;
		if (moved < target)
		{
			*value = target;
		}
	}
}
