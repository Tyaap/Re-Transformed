// Hand-written. SlMathUtils.h's out-of-line helpers; file name Guessed (no Wii U copies: inlined there).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

// the smaller of two values (returned by value)
float SlMinFloat(const float* a, const float* b)
{
	if (*a < *b)
	{
		return *a;
	}
	return *b;
}

float SlPowf(float x, float y)
{
	return static_cast<float>(pow(x, y));
}
